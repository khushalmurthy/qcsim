#include "qcsim/gates.hpp"

#include <cmath>
#include <numbers>
#include <stdexcept>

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

Mat2 rx(double /*theta*/) { throw std::logic_error("not implemented"); }

Mat2 ry(double /*theta*/) { throw std::logic_error("not implemented"); }

Mat2 rz(double /*theta*/) { throw std::logic_error("not implemented"); }

Mat2 u3(double /*theta*/, double /*phi*/, double /*lambda*/) {
  throw std::logic_error("not implemented");
}

}  // namespace qcsim::gates
