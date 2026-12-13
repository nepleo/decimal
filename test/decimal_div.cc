#include <gtest/gtest.h>

#include <decimal/decimal.h>

#include <array>
#include <cstdint>

namespace {

struct rounding_case {
  const char* input;
  std::array<const char*, 7> expected;
};

TEST(DecimalDivision, RoundingModes) {
  const std::array<round_mode, 7> modes = {round_mode::UP,       round_mode::DOWN,      round_mode::CEILING,
                                           round_mode::FLOOR,    round_mode::HALF_UP,   round_mode::HALF_DOWN,
                                           round_mode::HALF_EVEN};
  const std::array<rounding_case, 8> cases = {{
      {"5.5", {"6", "5", "6", "5", "6", "5", "6"}},
      {"2.5", {"3", "2", "3", "2", "3", "2", "2"}},
      {"1.6", {"2", "1", "2", "1", "2", "2", "2"}},
      {"1.1", {"2", "1", "2", "1", "1", "1", "1"}},
      {"-1.1", {"-2", "-1", "-1", "-2", "-1", "-1", "-1"}},
      {"-1.6", {"-2", "-1", "-1", "-2", "-2", "-2", "-2"}},
      {"-2.5", {"-3", "-2", "-2", "-3", "-3", "-2", "-2"}},
      {"-5.5", {"-6", "-5", "-5", "-6", "-6", "-5", "-6"}},
  }};

  for (const rounding_case& item : cases) {
    for (std::size_t i = 0; i < modes.size(); ++i) {
      EXPECT_EQ(decimal(item.input).set_scale(0, modes[i]).to_string(), item.expected[i]);
    }
    EXPECT_THROW(decimal(item.input).set_scale(0, round_mode::UNNECESSARY), std::runtime_error);
  }
  EXPECT_EQ(decimal("1.0").set_scale(0, round_mode::UNNECESSARY).to_string(), "1");
}

TEST(DecimalDivision, DivideOverloads) {
  EXPECT_EQ(decimal("1").divide(decimal("8")).to_string(), "0.125");
  EXPECT_EQ(decimal("10.00").divide(decimal("4"), round_mode::HALF_UP).to_string(), "2.50");
  EXPECT_EQ(decimal("1").divide(decimal("8"), 2, round_mode::HALF_UP).to_string(), "0.13");
  EXPECT_EQ(decimal("1").divide(decimal("8"), 2, static_cast<std::int32_t>(round_mode::HALF_EVEN)).to_string(),
           "0.12");
  EXPECT_EQ(decimal("1").divide(decimal("3"), math_context(5, round_mode::HALF_UP)).to_string(), "0.33333");
  EXPECT_EQ(decimal("12345678901234567890").divide(decimal("7"), math_context(8, round_mode::DOWN)).to_string(),
           "1.7636684E+18");
  EXPECT_THROW(decimal("1").divide(decimal("3")), std::runtime_error);
  EXPECT_THROW(decimal("1").divide(decimal("0")), std::runtime_error);
  EXPECT_THROW(decimal("0").divide(decimal("0")), std::runtime_error);
}

TEST(DecimalDivision, QuotientAndRemainder) {
  EXPECT_EQ(decimal("17.5").divide_to_integral_value(decimal("3")).to_string(), "5.0");
  EXPECT_EQ(decimal("17.5").remainder(decimal("3")).to_string(), "2.5");
  EXPECT_EQ(decimal("-17.5").remainder(decimal("3")).to_string(), "-2.5");

  const decimal dividend("12345678901234567890.25");
  const decimal divisor("97.5");
  const auto result = dividend.divide_and_remainder(divisor);
  EXPECT_EQ(result.first.multiply(divisor).add(result.second).compare_to(dividend), 0);
  EXPECT_TRUE(result.second.abs().compare_to(divisor.abs()) < 0);

  const auto contextual = decimal("12345").divide_and_remainder(decimal("12"), math_context(4));
  EXPECT_EQ(contextual.first.to_string(), "1028");
  EXPECT_EQ(contextual.second.to_string(), "9");
  EXPECT_THROW(decimal("12345").divide_to_integral_value(decimal("12"), math_context(3)), std::runtime_error);
}

TEST(DecimalDivision, IntegerModesAndContextRemainder) {
  const auto half_even = static_cast<std::int32_t>(round_mode::HALF_EVEN);
  EXPECT_EQ(decimal("1.25").set_scale(1, half_even).to_string(), "1.2");
  EXPECT_EQ(decimal("5.0").divide(decimal("4"), half_even).to_string(), "1.2");
  EXPECT_EQ(decimal("17.5").remainder(decimal("3"), math_context(2)).to_string(), "2.5");
}

TEST(DecimalDivision, InflatedOperands) {
  const decimal large("30000000000000000000");
  const decimal other("20000000000000000000");
  const auto mode = round_mode::HALF_EVEN;
  EXPECT_EQ(large.divide(decimal(2), 1, mode).to_string(), "15000000000000000000.0");
  EXPECT_EQ(decimal(4).divide(other, 20, mode).to_plain_string(), "0.00000000000000000020");
  EXPECT_EQ(large.divide(other, 2, mode).to_string(), "1.50");
  EXPECT_EQ(large.divide(other, math_context(5)).to_string(), "1.5");
}

}  // namespace

TEST(DecimalDivision, ZeroAndInvalidModes) {
  for (const decimal& a : {decimal::ZERO, decimal::ONE, decimal("-12345678901234567890")}) {
    EXPECT_THROW(a.divide(decimal::ZERO, 2, round_mode::DOWN), std::runtime_error);
    EXPECT_THROW(a.divide(decimal::ZERO, math_context(3)), std::runtime_error);
    EXPECT_THROW(a.divide(decimal::ONE, 8), std::invalid_argument);
    EXPECT_THROW(a.divide(decimal::ONE, 3, -1), std::invalid_argument);
  }
  EXPECT_EQ(decimal("0.000").divide(decimal("1.2"), math_context(5)).scale(), 2);
  EXPECT_EQ(decimal("1.00").divide(decimal("4.0"), math_context::UNLIMITED).to_string(), "0.25");
  EXPECT_THROW(decimal::try_multiply_divide_and_round(10, 7, 0, 1, round_mode::DOWN, 1), std::runtime_error);
}

TEST(DecimalDivision, ExactQuotientAndRemainderAcrossScales) {
  for (const auto* lhs : {"0.00", "0.001", "-5", "10.0000", "3E+33", "-123456789012345678901234567890.123"}) {
    for (const auto* rhs : {"1.2", "-2", "2.50E-23", "-99999999999999999999", "12345678901234567890123.4500"}) {
      SCOPED_TRACE(std::string(lhs) + " / " + rhs);
      const decimal a(lhs), b(rhs);
      for (const auto& mc : {math_context::UNLIMITED, math_context(64)}) {
        auto [q, r] = a.divide_and_remainder(b, mc);
        EXPECT_EQ(q.multiply(b).add(r).compare_to(a), 0);
        EXPECT_LT(r.abs().compare_to(b.abs()), 0);
        EXPECT_TRUE(r.is_zero() || r.signum() == a.signum());
        EXPECT_EQ(q.to_big_integer_exact().compare_to(q.to_big_integer()), 0);
      }
    }
  }
}
