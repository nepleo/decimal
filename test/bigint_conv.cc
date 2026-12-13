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
  EXPECT_EQ(bigint("42").double_value(), 42.0);
  EXPECT_EQ(bigint("42").float_value(), 42.0f);
}

TEST(BigintConversion, RadixPowersAndHash) {
  EXPECT_EQ(bigint::get_radix_conversion_cache(10, 3).to_string(), "100000000");
  EXPECT_EQ(bigint::get_radix_conversion_cache(10, 2).to_string(), "10000");
  EXPECT_EQ(bigint::long_radix_value(10).to_string(), "1000000000000000000");
  EXPECT_EQ(bigint("4294967298").hash_code(), 33);
  EXPECT_EQ(bigint("-4294967298").hash_code(), -33);
}

}  // namespace
