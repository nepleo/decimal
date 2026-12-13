#include <gtest/gtest.h>

#include <decimal/decimal.h>

#include <cstdint>
#include <utility>

namespace {

TEST(DecimalInternal, CompactHelpers) {
  EXPECT_EQ(decimal::long_digit_length(0), 1);
  EXPECT_EQ(decimal::long_digit_length(INT64_MAX), 19);
  EXPECT_EQ(decimal::saturate_long(INT64_MAX), INT32_MAX);
  EXPECT_EQ(decimal::saturate_long(INT64_MIN), INT32_MIN);
  EXPECT_TRUE(decimal::long_compare_magnitude(INT64_C(20), INT64_C(10)) > 0);
  EXPECT_GT(decimal("18446744073709551615").compare_to(decimal(1)), 0);
  EXPECT_EQ(decimal("18446744073709551615").compare_to(decimal("18446744073709551615")), 0);
  EXPECT_EQ(decimal::compact_val_for(bigint("123")), INT64_C(123));
  EXPECT_EQ(decimal::compact_val_for(bigint("9223372036854775808")), decimal::INFLATED);
  EXPECT_EQ(decimal::add_64(INT64_C(40), INT64_C(2)), INT64_C(42));
  EXPECT_EQ(decimal::add_64(INT64_MAX, INT64_C(1)), decimal::INFLATED);
  EXPECT_EQ(decimal::multiply_64(INT64_C(-6), INT64_C(7)), INT64_C(-42));
  EXPECT_EQ(decimal::multiply_64(INT64_MAX, INT64_C(2)), decimal::INFLATED);
  EXPECT_EQ(decimal::long_mul_pow10(INT64_C(123), 3), INT64_C(123000));
  EXPECT_EQ(decimal::long_mul_pow10(INT64_MAX, 1), decimal::INFLATED);
  EXPECT_EQ(decimal::compact_val_for(bigint("4294967298")), INT64_C(0x100000002));
  EXPECT_LT(decimal("18446744073709551615").compare_to(decimal("18446744073709551616")), 0);
  EXPECT_EQ(decimal::big_digit_length(bigint("99999999999999999999")), 20);
  EXPECT_EQ(decimal::precision_128(INT64_C(999999999999999999)), 18);
}

TEST(DecimalInternal, RoundingHelpers) {
  EXPECT_TRUE(decimal::common_need_increment(round_mode::UP, 1, -1, false));
  EXPECT_FALSE(decimal::common_need_increment(round_mode::DOWN, 1, 1, true));
  EXPECT_TRUE(decimal::common_need_increment(round_mode::HALF_EVEN, 1, 0, true));
  EXPECT_FALSE(decimal::common_need_increment(round_mode::HALF_EVEN, 1, 0, false));
  EXPECT_EQ(decimal::divide_and_round_64(25, 10, round_mode::HALF_EVEN), INT64_C(2));
  EXPECT_EQ(decimal::divide_and_round_64(35, 10, round_mode::HALF_EVEN), INT64_C(4));
  EXPECT_EQ(decimal::divide_and_round_by_10pow(bigint("12345"), 2, round_mode::HALF_UP).to_string(), "123");
  EXPECT_EQ(decimal::do_round(decimal("9.99"), math_context(2, round_mode::HALF_UP)).to_string(), "10");
  EXPECT_EQ(decimal("1.234").round(math_context(3, round_mode::DOWN)).to_string(), "1.23");
  EXPECT_THROW(decimal::divide_and_round_64(1, 3, round_mode::UNNECESSARY), std::runtime_error);
}

TEST(DecimalInternal, ScaleAndLayoutHelpers) {
  EXPECT_EQ(decimal::big_ten_to_the(25).to_string(), "10000000000000000000000000");
  EXPECT_EQ(decimal("12.3").big_mul_pow10(2).to_string(), "12300");
  EXPECT_EQ(decimal::big_mul_pow10(INT64_C(12), 3).to_string(), "12000");
  EXPECT_EQ(decimal::big_mul_pow10(bigint("12"), 3).to_string(), "12000");
  EXPECT_EQ(decimal::adjust_scale(3, -2), 5);
  EXPECT_EQ(decimal::parse_exp("1E-0012", 1, 6), INT64_C(-12));
  EXPECT_EQ(decimal::zero_value_of(7).scale(), 7);
  EXPECT_EQ(decimal::scaled_ten_pow(3, -1, 2).to_string(), "-10.00");
  EXPECT_TRUE(decimal::fraction_only(decimal("0.01")));
  EXPECT_FALSE(decimal::fraction_only(decimal("1.01")));
  EXPECT_TRUE(decimal::is_power_of_ten(INT64_C(1000000)));
  EXPECT_TRUE(decimal::is_power_of_ten(bigint("100000000000000000000")));
  EXPECT_TRUE(decimal("1E+3").is_power_of_ten_unscaled());
  EXPECT_EQ(decimal("1234567").layout_chars(true), "1234567");
  EXPECT_EQ(decimal("1E+7").to_engineering_string(), "10E+6");
  EXPECT_EQ(decimal("123.45").get_value_string(12345, bigint(), 2), "123.45");
  EXPECT_EQ(decimal("123.45").unscaled_long_value(), INT64_C(12345));
  EXPECT_EQ(decimal("123.45").unscaled_long_value_exact(), INT64_C(12345));
  EXPECT_EQ(decimal("123.45").inflated().to_string(), "12345");
  EXPECT_EQ(decimal("1").check_scale(INT64_C(10)), 10);
  EXPECT_EQ(decimal::check_scale_non_zero(INT64_C(-10)), -10);
  EXPECT_EQ(decimal::to_strict_bigint(bigint("42")).to_string(), "42");
  EXPECT_EQ(decimal::create_and_strip_zeros_to_match_scale(INT64_C(12000), 3, 0).to_string(), "12");
  EXPECT_EQ(decimal::strip_zeros_to_match_scale(bigint("12000"), decimal::INFLATED, 3, 0).to_string(), "12");
}

TEST(DecimalInternal, UnsignedDivisionAndRemainder) {
  const decimal divisor("4294967295");
  const auto ordinary = decimal("18446744073709539271").divide_and_remainder(divisor);
  EXPECT_EQ(ordinary.first.to_plain_string(), "4294967296");
  EXPECT_EQ(ordinary.second.to_plain_string(), "4294954951");

  const auto minimum = decimal("9223372036854775808").divide_and_remainder(divisor);
  EXPECT_EQ(minimum.first.to_plain_string(), "2147483648");
  EXPECT_EQ(minimum.second.to_plain_string(), "2147483648");
}

TEST(DecimalInternal, MutableBridgeHelpers) {
  mutable_bigint magnitude(bigint("12345678901234567890").mag_);
  EXPECT_EQ(decimal::mq_to_compact_value(magnitude, 1), decimal::INFLATED);
  EXPECT_EQ(decimal::mq_to_decimal(magnitude, -1, 2).to_string(), "-123456789012345678.90");
  std::pair<decimal, decimal> pair{decimal("1.2"), decimal("3.456")};
  decimal::match_scale(pair);
  EXPECT_EQ(pair.first.to_string(), "1.200");
  EXPECT_EQ(pair.second.to_string(), "3.456");
  EXPECT_TRUE(decimal::double_string_roundtrip("0.1", 0.1));
  EXPECT_FALSE(decimal::double_string_roundtrip("0.2", 0.1));
}

TEST(DecimalInternal, WideDivisionAndRounding) {
  const auto mode = round_mode::HALF_EVEN;
  constexpr __uint128_t two_to_64 = __uint128_t{1} << 64;
  EXPECT_FALSE(decimal::try_divide_and_round_128(10 * two_to_64, 10, 1, 0, mode, 0).has_value());
  const auto quotient = decimal::try_divide_and_round_128(two_to_64, 10, 1, 0, mode, 0);
  ASSERT_TRUE(quotient.has_value());
  EXPECT_EQ(quotient->to_string(), "1844674407370955162");
  const auto rounded = decimal::do_round_128(two_to_64, -1, 0, math_context(5, mode));
  ASSERT_TRUE(rounded.has_value());
  EXPECT_EQ(rounded->to_plain_string(), "-18447000000000000000");
  EXPECT_EQ(decimal::multiply_divide_and_round(5, 7, 2, 0, mode, 0).to_string(), "18");
  EXPECT_EQ(decimal::rounded_ten_power(-1, 3, 2, 1).to_string(), "-10.0");
}

}  // namespace
