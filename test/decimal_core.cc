#include <gtest/gtest.h>

#include <decimal/decimal.h>

#include <cstdint>
#include <limits>
#include <string>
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

TEST(DecimalInternal, DigitLengthAndTenPowers) {
  EXPECT_EQ(decimal::long_digit_length(INT64_C(-123456)), 6);
  EXPECT_EQ(decimal::big_digit_length(bigint::ZERO), 1);
  EXPECT_EQ(decimal::big_ten_to_the(-1).signum(), 0);
  EXPECT_EQ(decimal::big_mul_pow10(INT64_C(12), 0).to_string(), "12");
  EXPECT_EQ(decimal::big_mul_pow10(INT64_C(12), 20).to_string(), "12" + std::string(20, '0'));
  EXPECT_EQ(decimal::big_mul_pow10(bigint("12"), 0).to_string(), "12");
  EXPECT_EQ(decimal::big_mul_pow10(bigint("12"), 20).to_string(), "12" + std::string(20, '0'));
  EXPECT_EQ(decimal("1E+30").big_mul_pow10(0).to_string(), "1");
  EXPECT_EQ(decimal("1E+30").big_mul_pow10(2).to_string(), "100");
  EXPECT_EQ(decimal::compact_val_for(bigint::ZERO), 0);
  EXPECT_EQ(decimal::precision_128(static_cast<__uint128_t>(INT64_MAX) + 1), 19);
  const __uint128_t ten19 = decimal::WIDE_TEN_POWERS[0];
  EXPECT_EQ(decimal::precision_128(ten19 - 1), 19);
  EXPECT_EQ(decimal::precision_128(ten19), 20);
  EXPECT_EQ(decimal::value_of(decimal::INFLATED).to_string(), "-9223372036854775808");
  EXPECT_EQ(decimal::value_of(0, 20).scale(), 20);
  EXPECT_EQ(decimal::value_of(0, 4, 1).to_plain_string(), "0.0000");
  EXPECT_EQ(decimal::zero_value_of(16).scale(), 16);
  EXPECT_EQ(decimal::zero_value_of(-3).to_plain_string(), "0");
  EXPECT_EQ(decimal::zero_value_of(-3).scale(), -3);
}

TEST(DecimalInternal, RoundingModeMatrix) {
  EXPECT_THROW(decimal::common_need_increment(round_mode::UNNECESSARY, 1, 1, false), std::runtime_error);
  EXPECT_TRUE(decimal::common_need_increment(round_mode::CEILING, 1, -1, false));
  EXPECT_FALSE(decimal::common_need_increment(round_mode::CEILING, -1, 1, true));
  EXPECT_FALSE(decimal::common_need_increment(round_mode::FLOOR, 1, 1, true));
  EXPECT_TRUE(decimal::common_need_increment(round_mode::FLOOR, -1, -1, false));
  EXPECT_FALSE(decimal::common_need_increment(round_mode::HALF_UP, 1, -1, true));
  EXPECT_TRUE(decimal::common_need_increment(round_mode::HALF_DOWN, -1, 1, false));
  EXPECT_TRUE(decimal::common_need_increment(round_mode::HALF_UP, 1, 0, false));
  EXPECT_FALSE(decimal::common_need_increment(round_mode::HALF_DOWN, 1, 0, true));
  EXPECT_THROW(decimal::common_need_increment(static_cast<round_mode>(99), 1, 0, false), std::runtime_error);

  EXPECT_EQ(decimal::divide_and_round_64(INT64_C(5000000000000000000), INT64_C(6000000000000000000), round_mode::HALF_UP),
            1);
  EXPECT_EQ(decimal::divide_and_round_64(INT64_C(-5000000000000000000), INT64_C(6000000000000000000), round_mode::HALF_UP),
            -1);
  EXPECT_EQ(decimal::divide_and_round_64(25, 10, round_mode::HALF_DOWN), 2);
  EXPECT_EQ(decimal::divide_and_round_64(25, -10, round_mode::HALF_UP), -3);

  EXPECT_EQ(decimal::divide_and_round(25, 10, 1, round_mode::DOWN, 1).to_plain_string(), "0.2");
  EXPECT_EQ(decimal::divide_and_round(25, 10, 1, round_mode::HALF_UP, 1).to_plain_string(), "0.3");
  EXPECT_EQ(decimal::divide_and_round(250, 10, 3, round_mode::DOWN, 0).to_plain_string(), "0.025");
  EXPECT_EQ(decimal::divide_and_round(bigint("2500"), INT64_C(-10), 3, round_mode::DOWN, 0).to_plain_string(), "-0.25");
  EXPECT_EQ(decimal::divide_and_round(bigint("5000000000000000000"), INT64_C(6000000000000000000), round_mode::UP)
                .to_string(),
            "1");
  const bigint wide("100000000000000000000000000000");
  EXPECT_GT(decimal::divide_and_round(wide, INT64_C(3), 0, round_mode::HALF_UP, 0).precision(), 18);
  EXPECT_GT(decimal::divide_and_round(wide, bigint("7"), 2, round_mode::DOWN, 0).precision(), 18);
  EXPECT_EQ(decimal::divide_and_round(bigint("2500"), bigint("10"), 3, round_mode::DOWN, 0).to_plain_string(), "0.25");
  EXPECT_EQ(decimal::divide_and_round_by_10pow(wide, 25, round_mode::DOWN).to_string(), "10000");
  EXPECT_EQ(decimal::create_and_strip_zeros_to_match_scale(INT64_C(-1230), 4, 0).to_plain_string(), "-0.123");
  EXPECT_EQ(decimal::create_and_strip_zeros_to_match_scale(bigint("1234"), 2, 0).to_plain_string(), "12.34");
  EXPECT_EQ(decimal::create_and_strip_zeros_to_match_scale(bigint("1231"), 2, 0).to_plain_string(), "12.31");
  EXPECT_EQ(decimal::do_round(wide, 2, math_context::UNLIMITED).scale(), 2);
  EXPECT_EQ(decimal::do_round(wide, 0, math_context(5, round_mode::HALF_UP)).precision(), 5);
  EXPECT_EQ(decimal::do_round(bigint("1234567890123456789012345678901234567890"), 0, math_context(30, round_mode::DOWN))
                .precision(),
            30);
}

TEST(DecimalInternal, WideRoundFallbacks) {
  EXPECT_FALSE(decimal::do_round_128(123, 1, 0, math_context::UNLIMITED).has_value());
  EXPECT_FALSE(decimal::do_round_128(123, 1, 0, math_context(5, round_mode::HALF_UP)).has_value());
  EXPECT_FALSE(decimal::do_round_128(~__uint128_t{0}, 1, 0, math_context(2, round_mode::DOWN)).has_value());
  const __uint128_t edge = __uint128_t{10} << 64;
  EXPECT_FALSE(decimal::do_round_128(edge, -1, 4, math_context(20, round_mode::HALF_EVEN)).has_value());

  constexpr __uint128_t near = (__uint128_t{1} << 64) - 2;
  const auto stripped = decimal::try_divide_and_round_128(near, 2, 1, 2, round_mode::DOWN, 0);
  ASSERT_TRUE(stripped.has_value());
  EXPECT_EQ(stripped->signum(), 1);
  const auto bumped = decimal::try_divide_and_round_128(near + 1, 2, -1, 0, round_mode::UP, 0);
  ASSERT_TRUE(bumped.has_value());
  EXPECT_LT(bumped->signum(), 0);
  const auto compact_strip = decimal::try_divide_and_round_128(2500, 10, 1, 4, round_mode::DOWN, 1);
  ASSERT_TRUE(compact_strip.has_value());
  EXPECT_EQ(compact_strip->to_plain_string(), "0.025");
  const auto compact_round = decimal::try_divide_and_round_128(25, 10, -1, 1, round_mode::HALF_UP, 1);
  ASSERT_TRUE(compact_round.has_value());
  EXPECT_EQ(compact_round->to_plain_string(), "-0.3");

  EXPECT_FALSE(decimal::try_multiply_divide_and_round(INT64_MAX, INT64_MAX, decimal::INFLATED, 0, round_mode::DOWN, 0)
                   .has_value());
  EXPECT_FALSE(
      decimal::try_multiply_divide_and_round(INT64_MAX, INT64_MAX, 2, 0, round_mode::DOWN, 0).has_value());
  const auto product = decimal::multiply_divide_and_round(INT64_MAX, INT64_MAX, 3, 2, round_mode::DOWN, 0);
  EXPECT_GT(product.precision(), 18);
  EXPECT_EQ(decimal::multiply_divide_and_round(40, 25, 10, 3, round_mode::DOWN, 1).to_plain_string(), "0.1");
  EXPECT_EQ(decimal::scaled_ten_pow(20, -1, 3).signum(), -1);
  EXPECT_EQ(decimal::scaled_ten_pow(20, -1, 3).precision(), 21);
  EXPECT_EQ(decimal::rounded_ten_power(1, 5, 4, 2).to_plain_string(), "10.00");
  EXPECT_EQ(decimal::rounded_ten_power(1, 2, 6, 1).to_plain_string(), "0.0001");
  EXPECT_EQ(decimal::rounded_ten_power(-1, 4, 1, 3).to_plain_string(), "-1000.0");
}

TEST(DecimalInternal, MagnitudeComparisons) {
  EXPECT_EQ(decimal("0.0").compare_magnitude(decimal("0.00")), 0);
  EXPECT_EQ(decimal("0").compare_magnitude(decimal("5")), -1);
  EXPECT_EQ(decimal("5").compare_magnitude(decimal("0.0")), 1);
  EXPECT_LT(decimal("1").compare_magnitude(decimal("100")), 0);
  EXPECT_GT(decimal("1000").compare_magnitude(decimal("2.5")), 0);
  EXPECT_EQ(decimal("999999999999999999").compare_magnitude(decimal("999999999999999999.00000")), 0);
  const decimal compact_hi(INT64_C(922337203685477581));
  const decimal compact_max = decimal::value_of(INT64_MAX, 1);
  EXPECT_EQ(compact_hi.compare_magnitude(compact_max), 1);
  EXPECT_EQ(compact_max.compare_magnitude(compact_hi), -1);
  const decimal inflated_a("111111111111111111111");
  const decimal inflated_b("222222222222222222222");
  EXPECT_LT(inflated_a.compare_magnitude(inflated_b), 0);
  EXPECT_EQ(inflated_a.compare_magnitude(inflated_a.set_scale(4)), 0);

  EXPECT_EQ(decimal::compare_magnitude_normalized(INT64_C(100), 2, INT64_C(100), 2), 0);
  EXPECT_EQ(decimal::compare_magnitude_normalized(INT64_C(100), 1, INT64_C(1000), 2), 0);
  EXPECT_GT(decimal::compare_magnitude_normalized(INT64_MAX, 0, INT64_C(1), 5), 0);
  EXPECT_LT(decimal::compare_magnitude_normalized(INT64_C(1), 5, INT64_MAX, 0), 0);
  const bigint big("123456789012345678901234567890");
  EXPECT_LT(decimal::compare_magnitude_normalized(INT64_C(12), 2, big, 2), 0);
  EXPECT_GT(decimal::compare_magnitude_normalized(big, 0, big, 5), 0);
  EXPECT_EQ(decimal::compare_magnitude_normalized(big, 4, big, 4), 0);
  EXPECT_NE(decimal::compare_magnitude_normalized(INT64_MAX, 0, big, 6), 0);
  EXPECT_LT(decimal::compare_magnitude_normalized(INT64_MAX, 8, big, 0), 0);
  EXPECT_EQ(decimal::compare_magnitude_normalized(big, 3, big.multiply(10), 4), 0);
}

TEST(DecimalInternal, RemainingLineGaps) {
  EXPECT_EQ(decimal::big_ten_to_the(0).to_string(), "1");
  EXPECT_EQ(decimal::big_ten_to_the(5).to_string(), "100000");
  EXPECT_GE(decimal(999999.0, math_context(2, round_mode::HALF_UP)).precision(), 1);
  EXPECT_EQ(decimal(123456789.0, math_context(3, round_mode::DOWN)).precision(), 3);
  EXPECT_GT(decimal(0.1, math_context(30, round_mode::HALF_EVEN)).precision(), 18);

  const bigint numer("1" + std::string(30, '0'));
  EXPECT_EQ(decimal::divide_and_round(numer, bigint("10"), 0, round_mode::DOWN, 0).to_string(), "1" + std::string(29, '0'));
  EXPECT_GT(decimal::divide_and_round(numer, bigint("10"), 4, round_mode::DOWN, 0).precision(), 0);

  char buf[64];
  EXPECT_FALSE(decimal::scientific_chars(buf, buf + sizeof(buf), 1.25).empty());
  EXPECT_FALSE(decimal::scientific_chars(buf, buf + sizeof(buf), -1.25, 4).empty());
  EXPECT_EQ(decimal::normalize_shortest_double("1e+20"), "1.0E20");
  EXPECT_EQ(decimal::normalize_shortest_double("-1e-8"), "-1.0E-8");

  EXPECT_EQ(decimal("1.25").plus().to_plain_string(), "1.25");
  EXPECT_EQ(decimal("1.25").plus(math_context::UNLIMITED).to_plain_string(), "1.25");
  EXPECT_EQ(decimal("1.25").move_point_left(0).to_plain_string(), "1.25");
  EXPECT_EQ(decimal("1.25").move_point_right(0).to_plain_string(), "1.25");
  EXPECT_LE(decimal(INT64_C(1000000000000000000)).multiply(decimal(10), math_context(10, round_mode::HALF_UP)).precision(),
            10);
  EXPECT_EQ(decimal::do_round_value(decimal("1.25"), math_context::UNLIMITED).to_plain_string(), "1.25");

  std::pair<decimal, decimal> scales{decimal("1.200"), decimal("3.4")};
  decimal::match_scale(scales);
  EXPECT_EQ(scales.second.to_plain_string(), "3.400");

  EXPECT_GT(decimal::divide(INT64_C(12), 1, INT64_C(34), 3, INT64_C(1), math_context(6, round_mode::HALF_UP)).signum(),
            0);
  EXPECT_GT(decimal::divide(bigint("100"), 10, INT64_C(4), 2, INT64_C(0), math_context(8, round_mode::DOWN)).signum(),
            0);

  EXPECT_FALSE(decimal::is_power_of_ten(INT64_C(0)));
  EXPECT_FALSE(decimal::is_power_of_ten(INT64_C(12)));
  EXPECT_TRUE(decimal::is_power_of_ten(INT64_C(1000)));
  EXPECT_FALSE(decimal::is_power_of_ten(bigint::ZERO));
  EXPECT_FALSE(decimal::is_power_of_ten(bigint("-10")));
  EXPECT_TRUE(decimal::is_power_of_ten(bigint::ONE));
  EXPECT_FALSE(decimal::is_power_of_ten(bigint("12")));
  EXPECT_FALSE(decimal::is_power_of_ten(bigint("20")));
  EXPECT_TRUE(decimal::is_power_of_ten(bigint("1000")));

  EXPECT_EQ(decimal("1.5").multiply(decimal("2.5"), math_context::UNLIMITED).to_plain_string(), "3.75");
  EXPECT_EQ(decimal(42).to_long(), 42);
  EXPECT_EQ(decimal("-8").to_long(), -8);
  EXPECT_EQ(decimal("0.000").to_long_exact(), 0);

  const decimal near_one = decimal("1").subtract(decimal("1E-20"));
  EXPECT_GT(near_one.sqrt(math_context(1, round_mode::DOWN)).signum(), 0);
  EXPECT_GT(near_one.sqrt(math_context(1, round_mode::FLOOR)).signum(), 0);
  EXPECT_GT(decimal("1.4640").sqrt(math_context(3, round_mode::DOWN)).signum(), 0);
  EXPECT_GT(decimal("1.4640").sqrt(math_context(3, round_mode::FLOOR)).signum(), 0);
  EXPECT_GT(decimal("1.4642").sqrt(math_context(3, round_mode::UP)).signum(), 0);
  EXPECT_GT(decimal("1.4642").sqrt(math_context(3, round_mode::CEILING)).signum(), 0);
  for (const char* text : {"2", "3", "6", "7", "10", "0.2", "0.3", "1.1", "1.21", "4.0001", "9.0001", "0.999", "50"}) {
    const decimal value(text);
    for (int digits : {1, 2, 3, 8, 20}) {
      EXPECT_GT(value.sqrt(math_context(digits, round_mode::UP)).signum(), 0) << text;
      EXPECT_GT(value.sqrt(math_context(digits, round_mode::CEILING)).signum(), 0) << text;
    }
  }
  const decimal slightly = decimal::ONE.add(decimal::value_of(1, 30));
  EXPECT_GT(slightly.sqrt(math_context(5, round_mode::UP)).signum(), 0);
  EXPECT_GT(slightly.sqrt(math_context(5, round_mode::CEILING)).signum(), 0);
  EXPECT_GT(decimal(4).add(decimal::value_of(1, 20)).sqrt(math_context(8, round_mode::UP)).signum(), 0);
}

TEST(DecimalInternal, UncoveredBranches) {
  EXPECT_EQ(decimal(bigint("123"), 2, math_context::UNLIMITED).to_plain_string(), "1.23");
  EXPECT_EQ(decimal(std::int32_t{42}, math_context::UNLIMITED).to_plain_string(), "42");
  EXPECT_EQ(decimal(INT64_C(42), math_context::UNLIMITED).to_plain_string(), "42");

  EXPECT_GT(decimal::divide_and_round(bigint("5000000000000000001"), INT64_C(6000000000000000000), round_mode::HALF_UP)
                .signum(),
            0);
  EXPECT_LT(decimal::divide_and_round(bigint("10"), INT64_C(-3), round_mode::DOWN).signum(), 0);

  EXPECT_EQ(decimal::value_of(decimal::INFLATED, 2).scale(), 2);
  EXPECT_EQ(decimal::value_of(decimal::INFLATED, 2, 19).precision(), 19);
  EXPECT_EQ(decimal::value_of(INT64_C(20), 2, 2).to_plain_string(), "0.20");

  EXPECT_EQ(decimal(100).move_point_left(-2).to_plain_string(), "10000");
  EXPECT_EQ(decimal("1.000").move_point_right(1).to_plain_string(), "10.00");

  EXPECT_TRUE(decimal::multiply_mixed(0, bigint("5"), 2).is_zero());
  EXPECT_TRUE(decimal::multiply_inflated(bigint::ZERO, bigint("9"), 3).is_zero());

  const auto wide = (static_cast<__uint128_t>(1) << 64) - 1;
  EXPECT_TRUE(decimal::try_divide_and_round_128(wide, 2, 1, 0, round_mode::DOWN, 0).has_value());
  EXPECT_TRUE(decimal::try_divide_and_round_128(wide - 1, 2, 1, 4, round_mode::DOWN, 4).has_value());
  EXPECT_EQ(decimal::try_divide_and_round_128(25, 10, 1, 1, round_mode::DOWN, 1)->to_plain_string(), "0.2");
  EXPECT_LT(decimal::try_multiply_divide_and_round(INT64_C(-10), INT64_C(3), INT64_C(2), 0, round_mode::DOWN, 0)
                ->signum(),
            0);
  EXPECT_EQ(decimal::scaled_ten_pow(20, 1, 0).precision(), 21);
  EXPECT_LT(decimal::multiply_and_round(INT64_MAX, INT64_C(-10), 0, math_context(10, round_mode::DOWN)).signum(), 0);
  EXPECT_TRUE(decimal::do_round(INT64_C(0), 3, math_context(4, round_mode::HALF_UP)).is_zero());
  EXPECT_EQ(decimal::do_round(INT64_C(25), 1, math_context::UNLIMITED).to_plain_string(), "2.5");

  std::pair<decimal, decimal> aligned{decimal("1.20"), decimal("3.40")};
  decimal::match_scale(aligned);
  EXPECT_EQ(aligned.first.scale(), aligned.second.scale());

  const decimal wide_int(bigint("1" + std::string(20, '0')), 0);
  EXPECT_GT(wide_int.add(decimal("1.5"), math_context(8, round_mode::HALF_UP)).signum(), 0);
  EXPECT_LT(decimal::divide(INT64_C(-34), 1, INT64_C(34), 1, INT64_C(1), math_context(6, round_mode::HALF_UP)).signum(),
            0);
  EXPECT_EQ(decimal("10.0").to_long_exact(), 10);
  EXPECT_NE(decimal("0.0000001").layout_chars(true).find('E'), std::string::npos);
  EXPECT_EQ(decimal(100).divide_to_integral_value(decimal(3), math_context::UNLIMITED).to_plain_string(), "33");
  EXPECT_TRUE(decimal(1).divide_to_integral_value(decimal(5), math_context(4, round_mode::DOWN)).is_zero());
  EXPECT_EQ(decimal(100).divide_to_integral_value(decimal(3), math_context(2, round_mode::DOWN)).to_plain_string(),
            "33");

  const decimal forced(bigint::value_of(42), decimal::INFLATED, 0, 0);
  EXPECT_TRUE(forced.equals(decimal(42)));
  EXPECT_TRUE(decimal(42).equals(forced));
  EXPECT_EQ(decimal(3).min(decimal(1)).to_plain_string(), "1");
  EXPECT_EQ(decimal(1).max(decimal(3)).to_plain_string(), "3");
  EXPECT_EQ(decimal("1.25").abs(math_context(4, round_mode::HALF_UP)).to_plain_string(), "1.25");
  EXPECT_TRUE(decimal(bigint::ZERO, decimal::INFLATED, 3, 1).is_zero());
  EXPECT_EQ(decimal(2).pow(3, math_context(10, round_mode::HALF_UP)).to_plain_string(), "8");

  EXPECT_THROW(decimal("3000000000").to_int_exact(), std::runtime_error);
  EXPECT_THROW(decimal("40000").to_short_exact(), std::runtime_error);
  EXPECT_THROW(decimal("200").to_byte_exact(), std::runtime_error);

  mutable_bigint empty;
  EXPECT_TRUE(empty.to_decimal(1, 2).is_zero());
  EXPECT_TRUE(mutable_bigint(bigint("5")).to_decimal(0, 1).is_zero());

  EXPECT_LT(decimal::value_of(INT64_C(-5), 0, 1).signum(), 0);
  EXPECT_EQ(decimal::normalize_shortest_double(""), "0.0");
  EXPECT_FALSE(decimal::normalize_shortest_double("1.5").empty());
  EXPECT_FALSE(decimal::format_double_candidate(1.25, "1.25", "not-a-number").empty());
  EXPECT_TRUE(decimal::multiply_mixed(5, bigint::ZERO, 1).is_zero());
  EXPECT_TRUE(decimal::multiply_inflated(bigint::ONE, bigint::ZERO, 1).is_zero());
  EXPECT_GT(decimal::divide(INT64_C(34), 1, INT64_C(34), 1, INT64_C(1), math_context(6, round_mode::HALF_UP)).signum(),
            0);
  EXPECT_FALSE(wide_int.layout_chars(true).empty());
  EXPECT_FALSE(decimal::fraction_only(decimal::ZERO));
  EXPECT_GT(decimal(1).add(decimal::value_of(1, -20), math_context(6, round_mode::HALF_UP)).signum(), 0);
  EXPECT_GT(wide_int.add(decimal::value_of(1, 10), math_context(30, round_mode::HALF_UP)).signum(), 0);
  EXPECT_EQ(decimal("100.00").divide_to_integral_value(decimal(3), math_context(2, round_mode::DOWN)).to_plain_string(),
            "33");
  EXPECT_EQ(decimal(5).max(decimal(1)).to_plain_string(), "5");
  EXPECT_EQ(decimal(2).max(decimal(2)).to_plain_string(), "2");
  EXPECT_THROW(decimal("-3000000000").to_int_exact(), std::runtime_error);
  EXPECT_THROW(decimal("-40000").to_short_exact(), std::runtime_error);
  EXPECT_THROW(decimal("-200").to_byte_exact(), std::runtime_error);
  for (const char* text : {"0.99", "0.25", "3.99", "8.9", "15.9", "24.9", "48", "80", "99", "2.5", "0.5"}) {
    EXPECT_GE(decimal(text).sqrt(math_context(1, round_mode::DOWN)).signum(), 0);
    EXPECT_GE(decimal(text).sqrt(math_context(2, round_mode::FLOOR)).signum(), 0);
  }

  mutable_bigint odd_quot(bigint("3").mag_);
  EXPECT_TRUE(decimal::need_increment(INT64_MAX, round_mode::UP, 1, odd_quot, decimal::HALF_LONG_MIN_VALUE));
  EXPECT_TRUE(decimal::need_increment(INT64_MAX, round_mode::HALF_UP, -1, INT64_C(4), decimal::HALF_LONG_MIN_VALUE));
  EXPECT_EQ(decimal("-1.239").abs(math_context(3, round_mode::HALF_UP)).to_plain_string(), "1.24");
  EXPECT_EQ(decimal::scaled_ten_pow(4, 1, 2).to_plain_string(), "100.00");
  EXPECT_EQ(decimal::value_of(INT64_C(42), 0, 2).to_plain_string(), "42");
  EXPECT_GT(decimal::divide_small_fast_path(INT64_C(25), 0, INT64_C(4), 1, INT64_C(0),
                                            math_context(6, round_mode::HALF_UP))
                .signum(),
            0);
  EXPECT_EQ(decimal("1E-12").to_string(), "1E-12");
  EXPECT_EQ(decimal::divide_and_round(bigint("100"), INT64_C(-30), round_mode::UP).to_string(), "-4");
}

}  // namespace
