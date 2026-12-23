#include "qcsim/statevector.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <random>
#include <stdexcept>
#include <string>

namespace qcsim {

namespace {

void check_qubit(int qubit, int num_qubits) {
  if (qubit < 0 || qubit >= num_qubits)
    throw std::invalid_argument("qubit " + std::to_string(qubit) + " out of range for " +
                                std::to_string(num_qubits) + "-qubit state");
}

// Applies `u` to the amplitude pair (amps[i0], amps[i1]) in place. Both outputs
// depend on both inputs, so the old values are saved before writing.
void apply_to_pair(std::vector<std::complex<double>>& amps, std::size_t i0, std::size_t i1,
                   const Mat2& u) {
  const std::complex<double> a0 = amps[i0];
  const std::complex<double> a1 = amps[i1];
  amps[i0] = u[0] * a0 + u[1] * a1;
  amps[i1] = u[2] * a0 + u[3] * a1;
}

}  // namespace

StateVector::StateVector(int num_qubits) {
  // The range test must come first: shifting by >= the bit width is undefined.
  if (num_qubits < 0 || num_qubits >= std::numeric_limits<std::size_t>::digits ||
      (std::size_t{1} << num_qubits) > amps_.max_size())
    throw std::invalid_argument("unsupported number of qubits: " + std::to_string(num_qubits));
  num_qubits_ = num_qubits;
  amps_.assign(std::size_t{1} << num_qubits, 0.0);
  amps_[0] = 1.0;
}

int StateVector::num_qubits() const { return num_qubits_; }

const std::vector<std::complex<double>>& StateVector::amplitudes() const { return amps_; }

void StateVector::apply_1q(int k, const Mat2& u) {
  check_qubit(k, num_qubits_);
  const std::size_t stride = std::size_t{1} << k;
  // Indices with bit k clear form runs of length `stride`, one run per block of
  // 2 * stride. Each such i0 pairs with i0 + stride (bit k set), so every pair
  // is visited exactly once.
  for (std::size_t block = 0; block < amps_.size(); block += 2 * stride)
    for (std::size_t i0 = block; i0 < block + stride; ++i0)
      apply_to_pair(amps_, i0, i0 + stride, u);
}

void StateVector::apply_controlled_1q(int control, int target, const Mat2& u) {
  check_qubit(control, num_qubits_);
  check_qubit(target, num_qubits_);
  if (control == target) throw std::invalid_argument("control and target must differ");
  const std::size_t control_bit = std::size_t{1} << control;
  const std::size_t stride = std::size_t{1} << target;
  // Same pairing as apply_1q. Both indices of a pair share the control bit
  // (control != target), so testing i0 is enough.
  for (std::size_t block = 0; block < amps_.size(); block += 2 * stride)
    for (std::size_t i0 = block; i0 < block + stride; ++i0)
      if (i0 & control_bit) apply_to_pair(amps_, i0, i0 + stride, u);
}

std::vector<double> StateVector::probabilities() const {
  std::vector<double> probs(amps_.size());
  for (std::size_t i = 0; i < amps_.size(); ++i) probs[i] = std::norm(amps_[i]);
  return probs;
}

std::vector<std::uint64_t> StateVector::sample(int shots, std::uint64_t seed) const {
  if (shots < 0) throw std::invalid_argument("shots must be non-negative");
  std::vector<std::uint64_t> result;
  if (shots == 0) return result;

  // Inverse-CDF sampling: draw r in [0, total) and take the first index whose
  // cumulative probability exceeds r. A zero-probability state does not raise
  // the running sum, so it can never be the first to exceed r.
  std::vector<double> cdf = probabilities();
  for (std::size_t i = 1; i < cdf.size(); ++i) cdf[i] += cdf[i - 1];

  // Scaling r by the actual total absorbs rounding drift away from 1.
  const double total = cdf.back();
  if (!(total > 0.0) || !std::isfinite(total))
    throw std::runtime_error("cannot sample: total probability is zero or not finite");

  // r * total can still round up to total. `last` is the final index that raised
  // the sum, so capping the search there keeps the result valid.
  const auto last = std::lower_bound(cdf.begin(), cdf.end(), total);

  // The standard fixes mt19937_64's output but not the distributions', so the
  // conversion to [0, 1) is done by hand (top 53 bits) to be portable.
  std::mt19937_64 rng(seed);
  result.reserve(static_cast<std::size_t>(shots));
  for (int shot = 0; shot < shots; ++shot) {
    const double r = static_cast<double>(rng() >> 11) * 0x1.0p-53 * total;
    const auto it = std::upper_bound(cdf.begin(), last, r);
    result.push_back(static_cast<std::uint64_t>(it - cdf.begin()));
  }
  return result;
}

}  // namespace qcsim
