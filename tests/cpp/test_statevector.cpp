#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <random>
#include <stdexcept>
#include <vector>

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

// u3 angle that gives P(1) = p on a qubit starting in |0>.
double angle_for(double p) { return 2.0 * std::asin(std::sqrt(p)); }

// Product state with P(q0=1) = 0.2 and P(q2=1) = 0.4. Qubit 1 is definitely 0
// (or definitely 1 if `flip_q1`), so half the basis states have probability 0.
StateVector sampling_state(bool flip_q1) {
  StateVector sv(3);
  sv.apply_1q(0, g::u3(angle_for(0.2), 0.7, 0.0));
  if (flip_q1) sv.apply_1q(1, g::X);
  sv.apply_1q(2, g::u3(angle_for(0.4), -1.9, 0.0));
  return sv;
}

// Element by element, so a global phase (invisible to fidelity) still fails.
void expect_mat(const qcsim::Mat2& got, const qcsim::Mat2& want) {
  for (std::size_t i = 0; i < want.size(); ++i) {
    SCOPED_TRACE(::testing::Message() << "element " << i);
    expect_amp(got[i], want[i]);
  }
}

}  // namespace

// Expected values are cos/sin literals, derived by hand from the matrices in
// DESIGN.md rather than from the implementation's expressions.
TEST(GateMatrix, Rx) {
  // theta = 0.7: c = cos(0.35), s = sin(0.35).
  constexpr double c = 0.9393727128473789;
  constexpr double s = 0.34289780745545134;
  expect_mat(g::rx(0.7), {{{c, 0.0}, {0.0, -s}, {0.0, -s}, {c, 0.0}}});
}

TEST(GateMatrix, Ry) {
  // theta = 1.1: c = cos(0.55), s = sin(0.55).
  constexpr double c = 0.8525245220595057;
  constexpr double s = 0.5226872289306592;
  expect_mat(g::ry(1.1), {{{c, 0.0}, {-s, 0.0}, {s, 0.0}, {c, 0.0}}});
}

TEST(GateMatrix, Rz) {
  // theta = 0.9: c = cos(0.45), s = sin(0.45).
  constexpr double c = 0.9004471023526769;
  constexpr double s = 0.43496553411123023;
  expect_mat(g::rz(0.9), {{{c, -s}, {0.0, 0.0}, {0.0, 0.0}, {c, s}}});
}

TEST(GateMatrix, U3) {
  // theta = 1.3, phi = 0.4, lambda = 2.2.
  constexpr double c = 0.7960837985490559;  // cos(0.65)
  constexpr double s = 0.6051864057360395;  // sin(0.65)
  constexpr double cos_phi = 0.9210609940028851;
  constexpr double sin_phi = 0.3894183423086505;
  constexpr double cos_lam = -0.5885011172553458;
  constexpr double sin_lam = 0.8084964038195901;
  constexpr double cos_sum = -0.8568887533689473;  // cos(phi + lambda)
  constexpr double sin_sum = 0.5155013718214642;   // sin(phi + lambda)
  expect_mat(g::u3(1.3, 0.4, 2.2), {{{c, 0.0},
                                     {-cos_lam * s, -sin_lam * s},
                                     {cos_phi * s, sin_phi * s},
                                     {cos_sum * c, sin_sum * c}}});
}

TEST(GateMatrix, FixedGates) {
  const double r = 0.7071067811865476;  // 1/sqrt(2)
  const std::complex<double> i{0.0, 1.0};
  {
    SCOPED_TRACE("H");
    expect_mat(g::H, {{r, r, r, -r}});
  }
  {
    SCOPED_TRACE("X");
    expect_mat(g::X, {{0.0, 1.0, 1.0, 0.0}});
  }
  {
    SCOPED_TRACE("Y");
    expect_mat(g::Y, {{0.0, -i, i, 0.0}});
  }
  {
    SCOPED_TRACE("Z");
    expect_mat(g::Z, {{1.0, 0.0, 0.0, -1.0}});
  }
  {
    SCOPED_TRACE("S");
    expect_mat(g::S, {{1.0, 0.0, 0.0, i}});
  }
  {
    SCOPED_TRACE("Sdg");
    expect_mat(g::Sdg, {{1.0, 0.0, 0.0, -i}});
  }
  {
    SCOPED_TRACE("T");
    expect_mat(g::T, {{1.0, 0.0, 0.0, {r, r}}});
  }
  {
    SCOPED_TRACE("Tdg");
    expect_mat(g::Tdg, {{1.0, 0.0, 0.0, {r, -r}}});
  }
}

TEST(StateVector, ControlledRzRelativePhase) {
  // Control (q1) and target (q0) both in |+>. Only indices 2 and 3 have the
  // control set; they pick up e^{-i theta/2} and e^{+i theta/2}.
  StateVector sv(2);
  sv.apply_1q(0, g::H);
  sv.apply_1q(1, g::H);
  sv.apply_controlled_1q(1, 0, g::rz(0.9));

  constexpr double c = 0.9004471023526769;   // cos(0.45)
  constexpr double s = 0.43496553411123023;  // sin(0.45)
  const auto& a = sv.amplitudes();
  ASSERT_EQ(a.size(), 4u);
  expect_amp(a[0], 0.5);
  expect_amp(a[1], 0.5);
  expect_amp(a[2], {0.5 * c, -0.5 * s});
  expect_amp(a[3], {0.5 * c, 0.5 * s});
}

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

TEST(Probabilities, UnequalComplexStateInQubitOrder) {
  // Product state: P(q0=1) = 0.2, P(q1=1) = 0.3, P(q2=1) = 0.4. The distinct
  // values make any qubit-order mix-up visible; the phases must not matter.
  StateVector sv(3);
  sv.apply_1q(0, g::u3(angle_for(0.2), 0.7, 0.0));
  sv.apply_1q(1, g::u3(angle_for(0.3), 2.1, 0.0));
  sv.apply_1q(2, g::u3(angle_for(0.4), -1.3, 0.0));

  // Index i is P(q2) * P(q1) * P(q0) with q0 = bit 0 of i.
  const std::vector<double> want = {0.336, 0.084, 0.144, 0.036, 0.224, 0.056, 0.096, 0.024};
  const std::vector<double> got = sv.probabilities();
  ASSERT_EQ(got.size(), want.size());
  for (std::size_t i = 0; i < want.size(); ++i)
    EXPECT_NEAR(got[i], want[i], kTol) << "index " << i;
}

TEST(Probabilities, SizeIsTwoToTheN) {
  for (int n = 0; n <= 6; ++n) {
    const std::vector<double> got = StateVector(n).probabilities();
    ASSERT_EQ(got.size(), std::size_t{1} << n) << "n = " << n;
    for (std::size_t i = 0; i < got.size(); ++i)
      EXPECT_NEAR(got[i], i == 0 ? 1.0 : 0.0, kTol) << "n = " << n << ", index " << i;
  }
}

// Parameter: flip qubit 1, which moves the zero-probability indices from
// {2,3,6,7} (includes the last index) to {0,1,4,5} (includes the first).
class SampleDistributionTest : public ::testing::TestWithParam<bool> {};

TEST_P(SampleDistributionTest, CountsWithinFiveSigma) {
  constexpr int kShots = 1'000'000;
  constexpr std::uint64_t kSeed = 20260101;
  SCOPED_TRACE(::testing::Message() << "seed " << kSeed << ", flip_q1 " << GetParam());

  // (1 - 0.2 or 0.2) * (1 - 0.4 or 0.4), placed at the indices qubit 1 selects.
  const std::vector<double> want =
      GetParam() ? std::vector<double>{0.0, 0.0, 0.48, 0.12, 0.0, 0.0, 0.32, 0.08}
                 : std::vector<double>{0.48, 0.12, 0.0, 0.0, 0.32, 0.08, 0.0, 0.0};

  const std::vector<std::uint64_t> shots = sampling_state(GetParam()).sample(kShots, kSeed);
  ASSERT_EQ(shots.size(), static_cast<std::size_t>(kShots));

  std::vector<std::uint64_t> counts(want.size(), 0);
  for (const std::uint64_t index : shots) {
    ASSERT_LT(index, counts.size());
    ++counts[index];
  }

  for (std::size_t i = 0; i < want.size(); ++i) {
    if (want[i] == 0.0) {
      EXPECT_EQ(counts[i], 0u) << "index " << i;
    } else {
      const double mean = kShots * want[i];
      const double sigma = std::sqrt(kShots * want[i] * (1.0 - want[i]));
      EXPECT_NEAR(static_cast<double>(counts[i]), mean, 5.0 * sigma) << "index " << i;
    }
  }
}

INSTANTIATE_TEST_SUITE_P(FlipQubit1, SampleDistributionTest, ::testing::Bool());

TEST(Sample, SameSeedRepeatsAndDifferentSeedDiffers) {
  constexpr int kShots = 1000;
  constexpr std::uint64_t kSeed = 7;
  constexpr std::uint64_t kOtherSeed = 8;
  SCOPED_TRACE(::testing::Message() << "seeds " << kSeed << " and " << kOtherSeed);

  const StateVector sv = sampling_state(false);
  const auto first = sv.sample(kShots, kSeed);
  EXPECT_EQ(sv.sample(kShots, kSeed), first);
  EXPECT_EQ(sampling_state(false).sample(kShots, kSeed), first);
  EXPECT_NE(sv.sample(kShots, kOtherSeed), first);
}

TEST(Sample, ZeroShotsIsEmpty) {
  EXPECT_TRUE(sampling_state(false).sample(0, 7).empty());
}

TEST(InvalidArgument, ConstructorQubitCount) {
  EXPECT_THROW(StateVector{-1}, std::invalid_argument);
  EXPECT_THROW(StateVector{std::numeric_limits<int>::min()}, std::invalid_argument);
  EXPECT_THROW(StateVector{64}, std::invalid_argument);
  EXPECT_THROW(StateVector{std::numeric_limits<int>::max()}, std::invalid_argument);
}

TEST(InvalidArgument, Apply1qQubitOutOfRange) {
  for (const int n : {1, 3}) {
    SCOPED_TRACE(::testing::Message() << "n = " << n);
    StateVector sv(n);
    EXPECT_THROW(sv.apply_1q(-1, g::X), std::invalid_argument);
    EXPECT_THROW(sv.apply_1q(n, g::X), std::invalid_argument);
  }
}

TEST(InvalidArgument, ControlledQubits) {
  constexpr int n = 3;
  StateVector sv(n);
  EXPECT_THROW(sv.apply_controlled_1q(-1, 0, g::X), std::invalid_argument);
  EXPECT_THROW(sv.apply_controlled_1q(n, 0, g::X), std::invalid_argument);
  EXPECT_THROW(sv.apply_controlled_1q(0, -1, g::X), std::invalid_argument);
  EXPECT_THROW(sv.apply_controlled_1q(0, n, g::X), std::invalid_argument);
  for (int q = 0; q < n; ++q)
    EXPECT_THROW(sv.apply_controlled_1q(q, q, g::X), std::invalid_argument) << "qubit " << q;
}

TEST(InvalidArgument, NegativeShots) {
  const StateVector sv(2);
  EXPECT_THROW(sv.sample(-1, 7), std::invalid_argument);
  EXPECT_THROW(sv.sample(std::numeric_limits<int>::min(), 7), std::invalid_argument);
}

// apply_1q does not check unitarity, so a bad matrix gives an unsampleable state.
TEST(Sample, ZeroTotalProbabilityThrows) {
  StateVector sv(2);
  sv.apply_1q(0, qcsim::Mat2{0.0, 0.0, 0.0, 0.0});
  EXPECT_THROW(sv.sample(5, 1), std::runtime_error);
}

TEST(Sample, NanProbabilityThrows) {
  StateVector sv(2);
  sv.apply_1q(0, qcsim::Mat2{std::numeric_limits<double>::quiet_NaN(), 0.0, 0.0, 1.0});
  ASSERT_TRUE(std::isnan(sv.probabilities()[0]));
  EXPECT_THROW(sv.sample(5, 1), std::runtime_error);
}

TEST(Sample, InfiniteProbabilityThrows) {
  StateVector sv(2);
  // Finite, but its square overflows. An infinite entry would not do: complex
  // multiplication gives inf + NaN*i, whose norm is inf or NaN by library.
  sv.apply_1q(0, qcsim::Mat2{1e200, 0.0, 0.0, 1.0});
  ASSERT_TRUE(std::isinf(sv.probabilities()[0]));
  EXPECT_THROW(sv.sample(5, 1), std::runtime_error);
}
