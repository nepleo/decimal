#include <gtest/gtest.h>

#include <decimal/decimal.h>

#include <cmath>
#include <cstdint>
#include <limits>

namespace {

TEST(BigintConversion, RadixAndByteRoundTrip) {
  const bigint values[] = {bigint("0"), bigint("1"), bigint("-1"), bigint("127"), bigint("128"), bigint("-128"),
                           bigint("-129"), bigint("123456789012345678901234567890")};
  for (const bigint& value : values) {
    for (std::int32_t radix : {2, 8, 10, 16, 36}) {
      EXPECT_EQ(bigint(value.to_string(radix), radix).compare_to(value), 0);
    }
    const jarray<std::uint8_t> bytes = value.to_byte_array();
    EXPECT_EQ(bigint(bytes).compare_to(value), 0);
  }
  EXPECT_EQ(bigint("255").mag_serialized_form().length(), 1);
  EXPECT_EQ(bigint::ZERO.mag_serialized_form().length(), 0);
}

TEST(BigintConversion, PrimitiveConversions) {
  EXPECT_EQ(bigint("4294967295").to_int(), -1);
  EXPECT_EQ(bigint("4294967295").int_value(), -1);
  EXPECT_EQ(bigint("18446744073709551615").to_long(), INT64_C(-1));
  EXPECT_EQ(bigint("18446744073709551615").long_value(), INT64_C(-1));
  EXPECT_EQ(bigint("9223372036854775807").to_long_exact(), INT64_MAX);
  EXPECT_EQ(bigint("-9223372036854775808").long_value_exact(), INT64_MIN);
  EXPECT_EQ(bigint("2147483647").int_value_exact(), INT32_MAX);
  EXPECT_EQ(bigint("32767").short_value_exact(), INT16_MAX);
  EXPECT_EQ(bigint("127").byte_value_exact(), INT8_MAX);
  EXPECT_THROW(bigint("9223372036854775808").to_long_exact(), std::runtime_error);
  EXPECT_THROW(bigint("2147483648").to_int_exact(), std::runtime_error);
  EXPECT_THROW(bigint("32768").to_short_exact(), std::runtime_error);
  EXPECT_THROW(bigint("128").to_byte_exact(), std::runtime_error);
}

TEST(BigintConversion, FloatingConversions) {
  EXPECT_EQ(bigint("9007199254740992").to_double(), 9007199254740992.0);
  EXPECT_EQ(bigint("9007199254740993").to_double(), 9007199254740992.0);
  EXPECT_EQ(bigint("16777217").to_float(), 16777216.0f);
  EXPECT_TRUE(std::isinf(bigint::ONE.shift_left(2000).to_double()));
  EXPECT_TRUE(std::isinf(bigint::ONE.shift_left(200).to_float()));
  EXPECT_TRUE(std::isinf(bigint::ONE.negate().shift_left(200).to_float()));
  EXPECT_TRUE(std::isinf(bigint::ONE.negate().shift_left(2000).to_double()));
  EXPECT_EQ(bigint("42").double_value(), 42.0);
  EXPECT_EQ(bigint("42").float_value(), 42.0f);
  EXPECT_EQ(bigint::ZERO.to_float(), 0.0f);
  EXPECT_EQ(bigint::ZERO.to_double(), 0.0);

  // Exercise IEEE rounding paths for many exponents in the finite float/double ranges.
  for (int exp : {63, 64, 70, 80, 88, 96, 110, 126, 127, 200, 500, 1022, 1023, 1100}) {
    const bigint pos = bigint::ONE.shift_left(exp).add(bigint("3"));
    const bigint neg = pos.negate();
    const float pf = pos.to_float();
    const float nf = neg.to_float();
    const double pd = pos.to_double();
    const double nd = neg.to_double();
    EXPECT_EQ(std::signbit(nf), true);
    EXPECT_EQ(std::signbit(nd), true);
    if (exp <= 127) {
      EXPECT_TRUE(std::isfinite(pf));
    } else {
      EXPECT_TRUE(std::isinf(pf));
    }
    if (exp <= 1023) {
      EXPECT_TRUE(std::isfinite(pd));
    } else {
      EXPECT_TRUE(std::isinf(pd));
    }
  }
  // Force both n_bits==0 and high_bits==0 branches with odd top limbs.
  for (int exp : {88, 120, 152, 184, 536, 568, 600}) {
    const bigint v = bigint::ONE.shift_left(exp).add(bigint::ONE.shift_left(exp - 40)).add(7);
    EXPECT_GT(v.to_double(), 0.0);
    if (exp <= 127) EXPECT_GT(v.to_float(), 0.0f);
  }
}

TEST(BigintConversion, RadixPowersAndHash) {
  EXPECT_EQ(bigint::get_radix_conversion_cache(10, 3).to_string(), "100000000");
  EXPECT_EQ(bigint::get_radix_conversion_cache(10, 2).to_string(), "10000");
  EXPECT_EQ(bigint::long_radix_value(10).to_string(), "1000000000000000000");
  EXPECT_EQ(bigint("4294967298").hash_code(), 33);
  EXPECT_EQ(bigint("-4294967298").hash_code(), -33);
  EXPECT_TRUE(std::isinf(bigint::ONE.shift_left(200).negate().to_float()));
  EXPECT_TRUE(std::signbit(bigint::ONE.shift_left(200).negate().to_float()));
  EXPECT_TRUE(std::isinf(bigint::ONE.shift_left(2000).negate().to_double()));
  EXPECT_TRUE(std::signbit(bigint::ONE.shift_left(2000).negate().to_double()));
  EXPECT_EQ(bigint(INT64_MIN).to_double(), static_cast<double>(INT64_MIN));
  EXPECT_EQ(bigint(INT64_MIN).to_float(), static_cast<float>(INT64_MIN));
}

}  // namespace
