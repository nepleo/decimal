#include <gtest/gtest.h>

#include <decimal/decimal.h>

#include <cstdint>
#include <random>
#include <string>

namespace {

TEST(BigintConstructor, IntegerAndStringConstructors) {
  EXPECT_EQ(bigint().to_string(), "0");
  EXPECT_EQ(bigint(INT64_MIN).to_string(), "-9223372036854775808");
  EXPECT_EQ(bigint(INT64_MAX).to_string(), "9223372036854775807");
  EXPECT_EQ(bigint("123456789012345678901234567890").to_string(), "123456789012345678901234567890");
  EXPECT_EQ(bigint("-ffffffffffffffff", 16).to_string(16), "-ffffffffffffffff");
  EXPECT_EQ(bigint("1010101010101010", 2).to_string(), "43690");
  EXPECT_EQ(bigint("zzzzzz", 36).to_string(36), "zzzzzz");
  EXPECT_EQ(bigint::value_of(-16).to_string(), "-16");
}

TEST(BigintConstructor, BinaryConstructors) {
  const jarray<std::uint8_t> positive{UINT8_C(0x01), UINT8_C(0x00)};
  const jarray<std::uint8_t> negative{UINT8_C(0xff), UINT8_C(0x00)};
  const jarray<std::uint8_t> magnitude{UINT8_C(0x00), UINT8_C(0x80), UINT8_C(0x00)};
  EXPECT_EQ(bigint(positive).to_string(), "256");
  EXPECT_EQ(bigint(negative).to_string(), "-256");
  EXPECT_EQ(bigint(-1, magnitude, 1, 2).to_string(), "-32768");
  EXPECT_EQ(bigint(1, magnitude).to_string(), "32768");

  const jarray<std::uint32_t> positive_limbs{UINT32_C(0), UINT32_C(0x80000000)};
  const jarray<std::uint32_t> negative_limbs{UINT32_C(0xffffffff), UINT32_C(0xfffffffe)};
  EXPECT_EQ(bigint(positive_limbs).to_string(), "2147483648");
  EXPECT_EQ(bigint(negative_limbs).to_string(), "-2");
  EXPECT_EQ(bigint(1, jarray<std::uint32_t>{UINT32_C(1), UINT32_C(0)}).to_string(), "4294967296");
}

TEST(BigintConstructor, RandomConstructors) {
  std::mt19937_64 random(UINT64_C(0x123456789abcdef0));
  const bigint zero_bits(0, random);
  const bigint random_127(127, random);
  const bigint prime_64(64, 50, random);
  EXPECT_TRUE(zero_bits.is_zero());
  EXPECT_TRUE(random_127.signum() >= 0);
  EXPECT_TRUE(random_127.bit_length() <= 127);
  EXPECT_EQ(prime_64.bit_length(), 64);
  EXPECT_TRUE(prime_64.is_probable_prime(50));
}

TEST(BigintConstructor, InvalidConstructors) {
  EXPECT_THROW(bigint(""), std::invalid_argument);
  EXPECT_THROW(bigint("+"), std::invalid_argument);
  EXPECT_THROW(bigint("12z", 10), std::invalid_argument);
  EXPECT_THROW(bigint("10", 1), std::invalid_argument);
  EXPECT_THROW(bigint("10", 37), std::invalid_argument);
  EXPECT_THROW(bigint(jarray<std::uint8_t>{}), std::invalid_argument);
  EXPECT_THROW(bigint(0, jarray<std::uint8_t>{UINT8_C(1)}), std::invalid_argument);
  EXPECT_THROW(bigint(jarray<std::uint8_t>{UINT8_C(1)}, 1, 1), std::out_of_range);
}

TEST(BigintConstructor, MagnitudeBytesAndDecimalDigits) {
  const jarray<std::uint8_t> magnitude{0, 1, 2};
  EXPECT_EQ(bigint(magnitude, -1).to_string(), "-258");
  const std::string digits = "000123456789012345678901";
  EXPECT_EQ(bigint(digits, -1, static_cast<std::int32_t>(digits.size())).to_string(), "-123456789012345678901");
  EXPECT_EQ(bigint::parse_int_decimal(digits, 3, 8), 12345u);
  const jarray<std::uint8_t> negative{0, 0xfe, 0xff};
  const auto words = bigint::make_positive_bytes(negative, 1, 2);
  ASSERT_EQ(words.length(), 1);
  EXPECT_EQ(words[0], 257u);
}

TEST(BigintConstructor, ConstTwosComplementWords) {
  const jarray<std::uint32_t> negative{UINT32_MAX, UINT32_MAX - 1};
  const jarray<std::uint32_t> positive{0, 17};
  EXPECT_EQ(bigint::value_of(negative).to_string(), "-2");
  EXPECT_EQ(bigint::from_twos_complement(positive).to_string(), "17");
  EXPECT_EQ(bigint::value_of(positive).to_string(), "17");
  const jarray<std::uint32_t> empty;
  EXPECT_THROW(bigint::value_of(empty), std::invalid_argument);
  EXPECT_THROW(bigint::from_twos_complement(empty), std::invalid_argument);
}

}  // namespace
