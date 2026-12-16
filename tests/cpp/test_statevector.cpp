#include <cmath>
#include <complex>
#include <cstdint>
#include <numbers>
#include <random>

#include <gtest/gtest.h>

#include "qcsim/gates.hpp"
#include "qcsim/statevector.hpp"

namespace {

using qcsim::StateVector;
namespace g = qcsim::gates;

constexpr double kTol = 1e-12;
const double kInvSqrt2 = 1.0 / std::sqrt(2.0);

double norm_squared(const StateVector& sv) {
  double s = 0.0;
  for (const auto& a : sv.amplitudes()) s += std::norm(a);
  return s;
}

void expect_amp(std::complex<double> got, std::complex<double> want) {
  EXPECT_NEAR(got.real(), want.real(), kTol);
  EXPECT_NEAR(got.imag(), want.imag(), kTol);
}

}  // namespace

TEST(StateVector, NormPreservedUnderRandomGates) {
  constexpr int n = 5;
  std::mt19937_64 rng(12345);
  std::uniform_int_distribution<int> pick_gate(0, 11);
  std::uniform_int_distribution<int> pick_qubit(0, n - 1);
  std::uniform_real_distribution<double> pick_angle(-std::numbers::pi, std::numbers::pi);

  StateVector sv(n);
  for (int step = 0; step < 200; ++step) {
    const int q = pick_qubit(rng);
    switch (pick_gate(rng)) {
      case 0: sv.apply_1q(q, g::H); break;
      case 1: sv.apply_1q(q, g::X); break;
      case 2: sv.apply_1q(q, g::Y); break;
      case 3: sv.apply_1q(q, g::Z); break;
      case 4: sv.apply_1q(q, g::S); break;
      case 5: sv.apply_1q(q, g::T); break;
      case 6: sv.apply_1q(q, g::rx(pick_angle(rng))); break;
      case 7: sv.apply_1q(q, g::ry(pick_angle(rng))); break;
      case 8: sv.apply_1q(q, g::rz(pick_angle(rng))); break;
      case 9: sv.apply_1q(q, g::u3(pick_angle(rng), pick_angle(rng), pick_angle(rng))); break;
      default: {
        int t = pick_qubit(rng);
        if (t == q) t = (q + 1) % n;
        sv.apply_controlled_1q(q, t, pick_gate(rng) % 2 ? g::X : g::Z);
        break;
      }
    }
    ASSERT_NEAR(norm_squared(sv), 1.0, 1e-10) << "after step " << step;
  }
}

TEST(StateVector, XFlipsZero) {
  StateVector sv(1);
  sv.apply_1q(0, g::X);
  const auto& a = sv.amplitudes();
  ASSERT_EQ(a.size(), 2u);
  expect_amp(a[0], 0.0);
  expect_amp(a[1], 1.0);
}

TEST(StateVector, BellState) {
  StateVector sv(2);
  sv.apply_1q(0, g::H);
  sv.apply_controlled_1q(0, 1, g::X);
  const auto& a = sv.amplitudes();
  ASSERT_EQ(a.size(), 4u);
  expect_amp(a[0], kInvSqrt2);
  expect_amp(a[1], 0.0);
  expect_amp(a[2], 0.0);
  expect_amp(a[3], kInvSqrt2);
}

class GhzTest : public ::testing::TestWithParam<int> {};

TEST_P(GhzTest, AmplitudesAtEndpointsOnly) {
  const int n = GetParam();
  StateVector sv(n);
  sv.apply_1q(0, g::H);
  for (int k = 1; k < n; ++k) sv.apply_controlled_1q(0, k, g::X);

  const auto& a = sv.amplitudes();
  const std::uint64_t last = (std::uint64_t{1} << n) - 1;
  ASSERT_EQ(a.size(), last + 1);
  for (std::uint64_t i = 0; i <= last; ++i) {
    if (i == 0 || i == last)
      expect_amp(a[i], kInvSqrt2);
    else
      expect_amp(a[i], 0.0);
  }
}

INSTANTIATE_TEST_SUITE_P(Sizes, GhzTest, ::testing::Range(2, 11));
