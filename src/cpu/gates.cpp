#include "qcsim/gates.hpp"

#include <cmath>
#include <numbers>

namespace qcsim::gates {

namespace {
constexpr double kInvSqrt2 = 1.0 / std::numbers::sqrt2;
const cplx kI{0.0, 1.0};
const cplx kExpIPi4{kInvSqrt2, kInvSqrt2};
}  // namespace

const Mat2 H = {kInvSqrt2, kInvSqrt2, kInvSqrt2, -kInvSqrt2};
const Mat2 X = {0.0, 1.0, 1.0, 0.0};
const Mat2 Y = {0.0, -kI, kI, 0.0};
const Mat2 Z = {1.0, 0.0, 0.0, -1.0};
const Mat2 S = {1.0, 0.0, 0.0, kI};
const Mat2 Sdg = {1.0, 0.0, 0.0, -kI};
const Mat2 T = {1.0, 0.0, 0.0, kExpIPi4};
const Mat2 Tdg = {1.0, 0.0, 0.0, std::conj(kExpIPi4)};

// Rotations are exp(-i theta P / 2) = cos(theta/2) I - i sin(theta/2) P,
// valid because every Pauli P squares to I.
Mat2 rx(double theta) {
  const double c = std::cos(theta / 2.0);
  const double s = std::sin(theta / 2.0);
  return {c, -kI * s, -kI * s, c};
}

Mat2 ry(double theta) {
  const double c = std::cos(theta / 2.0);
  const double s = std::sin(theta / 2.0);
  return {c, -s, s, c};
}

Mat2 rz(double theta) {
  return {std::polar(1.0, -theta / 2.0), 0.0, 0.0, std::polar(1.0, theta / 2.0)};
}

// Qiskit's UGate. See DESIGN.md for the matrix.
Mat2 u3(double theta, double phi, double lambda) {
  const double c = std::cos(theta / 2.0);
  const double s = std::sin(theta / 2.0);
  return {c, -std::polar(1.0, lambda) * s, std::polar(1.0, phi) * s,
          std::polar(1.0, phi + lambda) * c};
}

}  // namespace qcsim::gates
