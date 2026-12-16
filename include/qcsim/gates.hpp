#pragma once

#include <array>
#include <complex>

namespace qcsim {

using cplx = std::complex<double>;

/// 2x2 complex matrix, row-major: {m00, m01, m10, m11}.
using Mat2 = std::array<cplx, 4>;

namespace gates {

extern const Mat2 H;
extern const Mat2 X;
extern const Mat2 Y;
extern const Mat2 Z;
extern const Mat2 S;
extern const Mat2 Sdg;
extern const Mat2 T;
extern const Mat2 Tdg;

/// Rotation about X: exp(-i theta X / 2).
Mat2 rx(double theta);
/// Rotation about Y: exp(-i theta Y / 2).
Mat2 ry(double theta);
/// Rotation about Z: exp(-i theta Z / 2).
Mat2 rz(double theta);
/// Generic single-qubit gate U3(theta, phi, lambda), Qiskit convention.
Mat2 u3(double theta, double phi, double lambda);

}  // namespace gates
}  // namespace qcsim
