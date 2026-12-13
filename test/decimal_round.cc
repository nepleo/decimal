#include <gtest/gtest.h>

#include <decimal/decimal.h>

#include <cstdint>

namespace {

TEST(DecimalRoundingScale, ScaleOperations) {
  EXPECT_EQ(decimal("1.23").set_scale(4).to_string(), "1.2300");
  EXPECT_EQ(decimal("1.235").set_scale(2, round_mode::HALF_EVEN).to_string(), "1.24");
  EXPECT_EQ(decimal("1.23").move_point_left(3).to_string(), "0.00123");
  EXPECT_EQ(decimal("1.23").move_point_right(3).to_string(), "1230");
  EXPECT_EQ(decimal("1.23").scale_by_power_of_ten(3).to_string(), "1.23E+3");
  EXPECT_EQ(decimal("1200.00").strip_trailing_zeros().to_string(), "1.2E+3");
  EXPECT_EQ(decimal("0.000").strip_trailing_zeros().to_string(), "0");
  EXPECT_EQ(decimal("123.45").scale(), 2);
  EXPECT_EQ(decimal("123.45").precision(), 5);
  EXPECT_EQ(decimal("123.45").unscaled_value().to_string(), "12345");
  EXPECT_EQ(decimal("123.45").ulp().to_string(), "0.01");
}

TEST(DecimalRoundingScale, PowerAndSquareRoot) {
  EXPECT_EQ(decimal("1.20").pow(3).to_string(), "1.728000");
  EXPECT_EQ(decimal("2").pow(10).to_string(), "1024");
  EXPECT_EQ(decimal("2").pow(-3, math_context(10, round_mode::HALF_EVEN)).to_string(), "0.125");
  EXPECT_EQ(decimal("4.00").sqrt(math_context::UNLIMITED).to_string(), "2.0");
  EXPECT_EQ(decimal("2").sqrt(math_context(10, round_mode::HALF_EVEN)).to_string(), "1.414213562");
  EXPECT_EQ(decimal("0.0000").sqrt(math_context(10)).to_string(), "0.00");
  EXPECT_THROW(decimal("2").pow(-1), std::invalid_argument);
  EXPECT_THROW(decimal("-1").sqrt(math_context::DECIMAL64), std::runtime_error);
  EXPECT_THROW(decimal("2").sqrt(math_context::UNLIMITED), std::runtime_error);
}

TEST(DecimalRoundingScale, ExactConversions) {
  EXPECT_EQ(decimal("123.99").to_int(), 123);
  EXPECT_EQ(decimal("-123.99").to_long(), INT64_C(-123));
  EXPECT_EQ(decimal("123.000").to_long_exact(), INT64_C(123));
  EXPECT_EQ(decimal("2147483647").to_int_exact(), INT32_MAX);
  EXPECT_EQ(decimal("32767").to_short_exact(), INT16_MAX);
  EXPECT_EQ(decimal("127").to_byte_exact(), INT8_MAX);
  EXPECT_EQ(decimal("123.99").to_big_integer().to_string(), "123");
  EXPECT_EQ(decimal("123.000").to_big_integer_exact().to_string(), "123");
  EXPECT_THROW(decimal("1.1").to_long_exact(), std::runtime_error);
  EXPECT_THROW(decimal("2147483648").to_int_exact(), std::runtime_error);
  EXPECT_THROW(decimal("32768").to_short_exact(), std::runtime_error);
  EXPECT_THROW(decimal("128").to_byte_exact(), std::runtime_error);
  EXPECT_THROW(decimal("1.1").to_big_integer_exact(), std::runtime_error);
}

}  // namespace

TEST(DecimalRoundingScale, ScaleOverflowAndZeroSaturation) {
  for (std::int64_t scale : {INT64_C(2147483648), INT64_C(-2147483649)}) {
    const auto limit = scale > 0 ? INT32_MAX : INT32_MIN;
    EXPECT_EQ(decimal::ZERO.check_scale(scale), limit);
    EXPECT_EQ(decimal::check_scale(0, scale), limit);
    EXPECT_EQ(decimal::check_scale(bigint::ZERO, scale), limit);
    EXPECT_THROW(decimal::check_scale_non_zero(scale), std::runtime_error);
    EXPECT_THROW(decimal::ONE.check_scale(scale), std::runtime_error);
    EXPECT_THROW(decimal::check_scale(1, scale), std::runtime_error);
    EXPECT_THROW(decimal::check_scale(bigint::ONE, scale), std::runtime_error);
  }
  EXPECT_THROW(decimal::adjust_scale(INT32_MIN, 1), std::runtime_error);
  EXPECT_THROW(decimal::adjust_scale(INT32_MAX, -1), std::runtime_error);
  EXPECT_THROW(decimal::ONE.set_scale(0, -1), std::invalid_argument);
  EXPECT_THROW(decimal::ONE.set_scale(0, 8), std::invalid_argument);
  EXPECT_THROW(decimal::scaled_ten_pow(-1, 1, 0), std::invalid_argument);
  EXPECT_THROW(decimal::create_and_strip_zeros_to_match_scale(10, INT32_MIN, INT64_MIN), std::runtime_error);
  EXPECT_THROW(decimal::create_and_strip_zeros_to_match_scale(bigint::TEN, INT32_MIN, INT64_MIN), std::runtime_error);
}

TEST(DecimalRoundingScale, PowersAndRootRounding) {
  EXPECT_EQ(decimal::ZERO.pow(0).to_string(), "1");
  EXPECT_EQ(decimal("0.00").pow(3).scale(), 6);
  EXPECT_EQ(decimal::TWO.pow(0, math_context(1)).to_string(), "1");
  EXPECT_EQ(decimal::TWO.pow(10, math_context::UNLIMITED).to_string(), "1024");
  EXPECT_EQ(decimal::TWO.pow(64).to_string(), "18446744073709551616");
  EXPECT_EQ(decimal("10000000000000000000").pow(2).to_string(), "1" + std::string(38, '0'));
  EXPECT_THROW(decimal::TWO.pow(1000000000), std::invalid_argument);
  EXPECT_THROW(decimal::TWO.pow(1000000000, math_context(1)), std::invalid_argument);
  EXPECT_THROW(decimal::TWO.pow(-1000000000, math_context(1)), std::invalid_argument);
  EXPECT_THROW(decimal::TWO.pow(10, math_context(1)), std::invalid_argument);
  EXPECT_THROW(decimal::ZERO.pow(-1, math_context(2)), std::runtime_error);
  for (const auto* input : {"0.0000000004", "0.0625", "1", "10", "100", "12345678901234567890123456789"}) {
    const decimal n(input);
    EXPECT_EQ(n.multiply(n).sqrt(math_context::UNLIMITED).compare_to(n), 0);
    for (int digits : {1, 3, 16, 34}) {
      const decimal lower = n.sqrt(math_context(digits, round_mode::FLOOR));
      const decimal upper = n.sqrt(math_context(digits, round_mode::CEILING));
      EXPECT_LE(lower.multiply(lower).compare_to(n), 0) << input;
      EXPECT_GE(upper.multiply(upper).compare_to(n), 0) << input;
    }
  }
  EXPECT_THROW(decimal::TWO.sqrt(math_context(4, round_mode::UNNECESSARY)), std::runtime_error);
}
