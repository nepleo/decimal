#include <gtest/gtest.h>

#include <decimal/decimal.h>

#include <cstdint>
#include <string>
#include <type_traits>
#include <utility>

static_assert(std::is_same_v<std::underlying_type_t<round_mode>, std::int32_t>);
static_assert(std::is_same_v<decltype(decimal_detail::count_trailing_zeros(std::uint32_t{})), int>);
static_assert(std::is_same_v<decltype(decimal_detail::count_leading_zeros(std::uint64_t{})), int>);
static_assert(std::is_same_v<decltype(std::declval<const bigint&>().bit_count()), int>);
static_assert(std::is_same_v<decltype(std::declval<const math_context&>().precision()), std::int32_t>);
static_assert(std::is_same_v<decltype(std::declval<const math_context&>().hash_code()), std::int32_t>);
static_assert(std::is_same_v<decltype(std::declval<const jarray<std::uint32_t>&>().length()), std::int32_t>);

TEST(Intrinsics, BitCounts) {
  for (std::int32_t bit = 0; bit < 32; ++bit) {
    const std::uint32_t value = UINT32_C(1) << bit;
    EXPECT_EQ(decimal_detail::count_trailing_zeros(value), bit);
    EXPECT_EQ(decimal_detail::count_leading_zeros(value), 31 - bit);
    EXPECT_EQ(bigint::value_of(value).bit_count(), 1);
  }
  for (std::int32_t bit = 0; bit < 64; ++bit) {
    EXPECT_EQ(decimal_detail::count_leading_zeros(UINT64_C(1) << bit), 63 - bit);
  }
  EXPECT_EQ(decimal_detail::count_trailing_zeros(std::uint32_t{0}), 32);
  EXPECT_EQ(decimal_detail::count_leading_zeros(std::uint64_t{0}), 64);
  EXPECT_EQ(bigint::value_of(UINT32_MAX).bit_count(), 32);
}

TEST(Intrinsics, SignedOverflow) {
  EXPECT_EQ(decimal::add_64(INT64_MAX, 1), decimal::INFLATED);
  EXPECT_EQ(decimal::add_64(INT64_MAX, -1), INT64_MAX - 1);
  EXPECT_EQ(decimal::add_64(INT64_MIN, -1), decimal::INFLATED);
  EXPECT_EQ(decimal::multiply_64(INT64_MAX, 2), decimal::INFLATED);
  EXPECT_EQ(decimal::multiply_64(-3, -7), 21);
  EXPECT_EQ(decimal::multiply_64(INT64_MIN, -1), decimal::INFLATED);
}

TEST(Intrinsics, WideProduct) {
  const auto check_product = [](std::uint64_t lhs, std::uint64_t rhs) {
    const bigint actual = bigint(std::to_string(lhs)).multiply(bigint(std::to_string(rhs)));
    const __uint128_t expected = static_cast<__uint128_t>(lhs) * rhs;
    const auto high = static_cast<std::uint64_t>(actual.shift_right(64).long_value());
    EXPECT_EQ(high, static_cast<std::uint64_t>(expected >> 64));
    EXPECT_EQ(static_cast<std::uint64_t>(actual.long_value()), static_cast<std::uint64_t>(expected));
  };
  check_product(UINT64_MAX, UINT64_MAX);
  check_product(UINT64_C(1) << 32, UINT64_C(1) << 32);

  std::uint64_t state = UINT64_C(0x9e3779b97f4a7c15);
  for (std::int32_t i = 0; i < 10000; ++i) {
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    const std::uint64_t lhs_word = state;
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    check_product(lhs_word, state);
  }
}

TEST(Intrinsics, DecimalArithmetic) {
  const decimal lhs = decimal::value_of(std::int64_t{922337203685477580});
  const decimal rhs = decimal::value_of(std::int64_t{10});
  const decimal product = lhs.multiply(rhs);

  EXPECT_EQ(product.to_plain_string(), "9223372036854775800");

  const decimal rounded_product = lhs.multiply(rhs, math_context(10, round_mode::HALF_UP));
  EXPECT_EQ(rounded_product.to_plain_string(), "9223372037000000000");

  const decimal quotient = product.divide(decimal::value_of(std::int64_t{3}), 0, round_mode::HALF_UP);
  EXPECT_EQ(quotient.to_plain_string(), "3074457345618258600");

  const decimal fast_dividend = decimal::value_of(std::int64_t{92233720368547758});
  const decimal fast_divisor = decimal::value_of(std::int64_t{99999999999999999});
  const decimal fast_quotient = fast_dividend.divide(fast_divisor, math_context(17, round_mode::HALF_UP));
  EXPECT_EQ(fast_quotient.to_plain_string(), "0.92233720368547759");
}

TEST(Intrinsics, UnsignedMagnitude) {
  EXPECT_EQ(decimal_detail::unsigned_magnitude(INT64_MIN), UINT64_C(1) << 63);
  EXPECT_EQ(decimal_detail::unsigned_magnitude(42), 42u);
}

TEST(Intrinsics, WideDivision) {
  const auto result = decimal("18446744073709551616").divide_and_remainder(decimal(10));
  EXPECT_EQ(result.first.to_plain_string(), "1844674407370955161");
  EXPECT_EQ(result.second.to_plain_string(), "6");
}
