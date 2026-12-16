#pragma once

#include <complex>
#include <cstdint>
#include <vector>

#include "qcsim/gates.hpp"

namespace qcsim {

/// Dense statevector of `num_qubits` qubits.
///
/// Ordering: qubit k is bit k of the amplitude index (qubit 0 is the least
/// significant bit), matching Qiskit. See DESIGN.md.
class StateVector {
 public:
  /// Allocates 2^num_qubits amplitudes initialised to |0...0>.
  explicit StateVector(int num_qubits);

  int num_qubits() const;
  const std::vector<std::complex<double>>& amplitudes() const;

  /// Applies the 2x2 unitary `u` to qubit `k`.
  void apply_1q(int k, const Mat2& u);

  /// Applies `u` to `target` on the subspace where `control` is |1>.
  void apply_controlled_1q(int control, int target, const Mat2& u);

  /// Returns |amplitude|^2 for every basis state.
  std::vector<double> probabilities() const;

  /// Draws `shots` basis-state indices from the measurement distribution.
  std::vector<std::uint64_t> sample(int shots, std::uint64_t seed) const;

 private:
  int num_qubits_ = 0;
  std::vector<std::complex<double>> amps_;
};

}  // namespace qcsim
