#include <gtest/gtest.h>

#include <decimal/decimal.h>

#include <cmath>
#include <cstdint>
#include <limits>
#include <string>
#include <string_view>
#include <type_traits>

namespace {

// Require direct construction from raw values while preserving copy and move semantics.
static_assert(std::is_constructible_v<decimal, std::int32_t> && !std::is_convertible_v<std::int32_t, decimal>);
static_assert(std::is_constructible_v<decimal, std::int64_t> && !std::is_convertible_v<std::int64_t, decimal>);
static_assert(std::is_constructible_v<decimal, bigint> && !std::is_convertible_v<bigint, decimal>);
static_assert(!std::is_convertible_v<double, decimal>);
static_assert(!std::is_convertible_v<const char*, decimal>);
static_assert(!std::is_convertible_v<std::string, decimal>);
static_assert(!std::is_convertible_v<std::string_view, decimal>);
static_assert(!std::is_convertible_v<std::int32_t, math_context>);
static_assert(std::is_convertible_v<const decimal&, decimal>);
static_assert(std::is_convertible_v<decimal&&, decimal>);

TEST(DecimalConstructor, DefaultConstructor) {
  const decimal value;
  EXPECT_EQ(value.signum(), 0);
  EXPECT_EQ(value.scale(), 0);
  EXPECT_EQ(value.precision(), 1);
  EXPECT_EQ(value.to_string(), "0");
}

TEST(DecimalConstructor, StringConstructors) {
  const char text[] = "xx-123.450E+2yy";
  EXPECT_EQ(decimal(text, 2, 11).to_string(), "-12345.0");
  EXPECT_EQ(decimal("+001.2300").to_string(), "1.2300");
  EXPECT_EQ(decimal(std::string("123456789012345678901234567890.25")).to_string(),
           "123456789012345678901234567890.25");
  EXPECT_EQ(decimal(std::string_view("0.00000125")).to_string(), "0.00000125");
  EXPECT_EQ(decimal("9.999", math_context(3, round_mode::HALF_UP)).to_string(), "10.0");
  EXPECT_EQ(decimal(std::string("1.2345"), math_context(3, round_mode::DOWN)).to_string(), "1.23");
  EXPECT_EQ(decimal(std::string_view("1.2355"), math_context(4, round_mode::HALF_EVEN)).to_string(), "1.236");
}

TEST(DecimalConstructor, NumericConstructors) {
  EXPECT_EQ(decimal(INT32_MIN).to_string(), "-2147483648");
  EXPECT_EQ(decimal(INT64_MAX).to_string(), "9223372036854775807");
  EXPECT_EQ(decimal(INT64_MIN).to_string(), "-9223372036854775808");
  EXPECT_EQ(decimal(INT64_MAX, math_context(5, round_mode::HALF_UP)).to_string(), "9.2234E+18");

  const bigint huge("123456789012345678901234567890");
  EXPECT_EQ(decimal(huge).to_string(), "123456789012345678901234567890");
  EXPECT_EQ(decimal(huge, 4).to_string(), "12345678901234567890123456.7890");
  EXPECT_EQ(decimal(huge, math_context(6, round_mode::DOWN)).to_string(), "1.23456E+29");
  EXPECT_EQ(decimal(huge, 4, math_context(6, round_mode::HALF_UP)).to_string(), "1.23457E+25");

  EXPECT_EQ(decimal(0.5).to_string(), "0.5");
  EXPECT_EQ(decimal(0.1).to_string(), "0.1000000000000000055511151231257827021181583404541015625");
  EXPECT_EQ(decimal(0.1, math_context(6, round_mode::HALF_EVEN)).to_string(), "0.100000");
  EXPECT_EQ(decimal::value_of(0.1).to_string(), "0.1");
}

TEST(DecimalConstructor, InvalidConstructors) {
  EXPECT_THROW(decimal(""), std::runtime_error);
  EXPECT_THROW(decimal("+"), std::runtime_error);
  EXPECT_THROW(decimal("."), std::runtime_error);
  EXPECT_THROW(decimal("1.2.3"), std::runtime_error);
  EXPECT_THROW(decimal("1E"), std::runtime_error);
  EXPECT_THROW(decimal("1E+"), std::runtime_error);
  EXPECT_THROW(decimal("1x"), std::runtime_error);
  EXPECT_THROW(decimal("1E2147483648"), std::runtime_error);
  EXPECT_THROW(decimal{std::numeric_limits<double>::infinity()}, std::runtime_error);
  EXPECT_THROW(decimal{std::numeric_limits<double>::quiet_NaN()}, std::runtime_error);
}

TEST(DecimalConstructor, Int32WithPrecision) {
  EXPECT_EQ(decimal(std::int32_t{12345}, math_context(3)).to_plain_string(), "12300");
}

}  // namespace

TEST(DecimalConstructor, ExponentBoundsWithoutNullTerminator) {
  const char incomplete[] = {'1', 'e', '-'};
  for (std::size_t size : {2u, 3u}) {
    const std::string_view text(incomplete, size);
    EXPECT_THROW(decimal{text}, std::runtime_error);
  }
  EXPECT_EQ(decimal("1e+0000000000000000000000003").to_plain_string(), "1000");
  EXPECT_EQ(decimal("1E-2147483647").scale(), INT32_MAX);
  EXPECT_EQ(decimal("10E+2147483647").scale(), -INT32_MAX);
  for (const auto* input : {"1e/", "1e:", "1e12345678901", "1.0e-2147483647",
                            "1000000000000000000e2147483648", "12345678901234567890.2.3",
                            "12345678901234567890x", ".E+00000000000000000001"}) {
    EXPECT_THROW(decimal{input}, std::runtime_error) << input;
  }
}

TEST(DecimalConstructor, PrecisionAcrossStorageBoundaries) {
  for (const auto* input : {"-0.0000", "+000000000000000000000000.12", "-0000000000000000000000009.99",
                            "9223372036854775807", "-9223372036854775808", "123456789012345678901234567890",
                            "-999999999999999999999999999999.99e-8", "0.000001234500000000000001e+35"}) {
    SCOPED_TRACE(input);
    const decimal original(input);
    for (int digits : {1, 3, 18, 19, 20, 30, 34}) {
      const math_context mc(digits, round_mode::HALF_EVEN);
      const auto expected = original.round(mc).to_string();
      EXPECT_EQ(decimal(input, mc).to_string(), expected);
      EXPECT_EQ(decimal(original.unscaled_value(), original.scale(), mc).to_string(), expected);
    }
  }
}

TEST(DecimalConstructor, DoublePrecisionDropAndZeroSignificand) {
  EXPECT_TRUE(decimal(0.0).is_zero());
  EXPECT_TRUE(decimal(-0.0).is_zero());
  EXPECT_TRUE(decimal(0.0, math_context(4, round_mode::DOWN)).is_zero());
  EXPECT_EQ(decimal(1.0).to_string(), "1");
  EXPECT_EQ(decimal(2.0).to_string(), "2");
  EXPECT_EQ(decimal(0.5).to_string(), "0.5");
  EXPECT_EQ(decimal(3.0).to_string(), "3");
  EXPECT_EQ(decimal(8.0).to_string(), "8");

  const double samples[] = {1.0, 2.0, 3.0, 0.5, 0.1, 9999999.0, std::ldexp(1.0, 70), std::ldexp(1.0, 100)};
  for (double value : samples) {
    const decimal exact(value);
    for (int digits : {1, 5, 12, 20}) {
      for (round_mode mode : {round_mode::DOWN, round_mode::HALF_UP, round_mode::HALF_EVEN}) {
        const math_context mc(digits, mode);
        EXPECT_EQ(decimal(value, mc).compare_to(exact.round(mc)), 0) << value << " digits=" << digits;
      }
    }
  }
  EXPECT_EQ(decimal(9999999.0, math_context(1, round_mode::HALF_UP)).to_string(), "1E+7");
}

TEST(DecimalConstructor, IntegerAndStringPrecisionLoops) {
  EXPECT_EQ(decimal(INT64_MIN, math_context(0)).compare_to(decimal(INT64_MIN)), 0);
  EXPECT_EQ(decimal(INT64_MIN, math_context(19, round_mode::DOWN)).compare_to(decimal(INT64_MIN)), 0);
  EXPECT_EQ(decimal(INT64_MIN, math_context(5, round_mode::HALF_UP))
                .compare_to(decimal(INT64_MIN).round(math_context(5, round_mode::HALF_UP))),
            0);
  EXPECT_EQ(decimal(INT64_C(9999999), math_context(1, round_mode::HALF_UP)).to_string(), "1E+7");
  EXPECT_EQ(decimal(std::int32_t{99999}, math_context(1, round_mode::HALF_UP)).to_string(), "1E+5");
  EXPECT_EQ(decimal(std::int32_t{42}, math_context(0)).to_string(), "42");

  EXPECT_EQ(decimal("9999999", math_context(1, round_mode::HALF_UP)).to_string(), "1E+7");
  EXPECT_EQ(decimal(std::string(25, '1'), math_context(10, round_mode::DOWN)).precision(), 10);
  EXPECT_EQ(decimal(std::string(40, '9'), math_context(20, round_mode::HALF_UP)).precision(), 20);
  EXPECT_EQ(decimal::big_ten_to_the(-1).signum(), 0);
  EXPECT_EQ(decimal::big_ten_to_the(0).to_string(), "1");
  EXPECT_EQ(decimal::big_ten_to_the(3).to_string(), "1000");
}

TEST(DecimalConstructor, DoubleAndInt64Edges) {
  EXPECT_EQ(decimal(0.0).to_string(), "0");
  EXPECT_EQ(decimal(-0.0).signum(), 0);
  EXPECT_EQ(decimal(-0.0).precision(), 1);
  EXPECT_EQ(decimal(-8.0).to_string(), "-8");
  EXPECT_EQ(decimal(std::ldexp(1.0, 10)).to_string(), "1024");
  EXPECT_EQ(decimal(-0.5, math_context(2, round_mode::DOWN)).to_plain_string(), "-0.5");
  const decimal wide(std::ldexp(1.0, 80), math_context(4, round_mode::HALF_EVEN));
  EXPECT_EQ(wide.precision(), 4);
  EXPECT_GT(wide.signum(), 0);
  const double sub = std::numeric_limits<double>::denorm_min();
  const decimal sub_exact(sub);
  const decimal sub_rounded(sub, math_context(2, round_mode::HALF_UP));
  const decimal neg_sub(-sub, math_context(3, round_mode::DOWN));
  EXPECT_GT(sub_exact.signum(), 0);
  EXPECT_LE(sub_rounded.precision(), 2);
  EXPECT_LT(neg_sub.signum(), 0);
  EXPECT_EQ(decimal(std::int32_t{999}, math_context(1, round_mode::HALF_UP)).to_string(), "1E+3");
  EXPECT_EQ(decimal(INT64_MIN, math_context(3, round_mode::DOWN)).to_string(), "-9.22E+18");
  EXPECT_EQ(decimal(INT64_MIN, math_context(1, round_mode::DOWN)).to_string(), "-9E+18");
  EXPECT_EQ(decimal(INT64_MIN, math_context(19, round_mode::HALF_UP)).to_string(), "-9223372036854775808");
  EXPECT_EQ(decimal(INT64_MIN, math_context(20, round_mode::HALF_EVEN)).to_plain_string(), "-9223372036854775808");
}
