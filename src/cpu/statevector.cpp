#include "qcsim/statevector.hpp"

#include <stdexcept>

namespace qcsim {

StateVector::StateVector(int /*num_qubits*/) {
  throw std::logic_error("not implemented");
}

int StateVector::num_qubits() const {
  throw std::logic_error("not implemented");
}

const std::vector<std::complex<double>>& StateVector::amplitudes() const {
  throw std::logic_error("not implemented");
}

void StateVector::apply_1q(int /*k*/, const Mat2& /*u*/) {
  throw std::logic_error("not implemented");
}

void StateVector::apply_controlled_1q(int /*control*/, int /*target*/, const Mat2& /*u*/) {
  throw std::logic_error("not implemented");
}

std::vector<double> StateVector::probabilities() const {
  throw std::logic_error("not implemented");
}

std::vector<std::uint64_t> StateVector::sample(int /*shots*/, std::uint64_t /*seed*/) const {
  throw std::logic_error("not implemented");
}

}  // namespace qcsim
