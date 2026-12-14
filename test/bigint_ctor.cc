#include <gtest/gtest.h>

#include <decimal/decimal.h>

#include <cstdint>
#include <initializer_list>
#include <random>
#include <string>
#include <type_traits>

namespace {

using Words = jarray<std::uint32_t>;
static_assert(!std::is_convertible_v<std::int32_t, Words>);
static_assert(!std::is_convertible_v<std::initializer_list<std::uint32_t>, Words>);
static_assert(!std::is_convertible_v<std::uint32_t, mutable_bigint>);
static_assert(!std::is_convertible_v<const Words&, mutable_bigint>);
static_assert(!std::is_convertible_v<Words&&, mutable_bigint>);
static_assert(!std::is_convertible_v<bigint, mutable_bigint>);
static_assert(!std::is_convertible_v<std::uint32_t, signed_mutable_bigint>);
static_assert(!std::is_convertible_v<mutable_bigint, signed_mutable_bigint>);
static_assert(!std::is_convertible_v<std::int64_t, bigint>);
static_assert(!std::is_convertible_v<std::string, bigint>);
static_assert(!std::is_convertible_v<const Words&, bigint>);
static_assert(!std::is_convertible_v<Words&&, bigint>);
static_assert(!std::is_convertible_v<jarray<std::uint8_t>, bigint>);
static_assert(std::is_convertible_v<const bigint&, bigint>);
static_assert(std::is_convertible_v<bigint&&, bigint>);

TEST(BigintConstructor, DigitGroupBounds) {
  EXPECT_EQ(bigint::parse_group("xFfFfFfFfy", 1, 9, 16), UINT32_MAX);
  EXPECT_EQ(bigint::parse_int_decimal("4294967295", 0, 10), UINT32_MAX);
  EXPECT_THROW(bigint::parse_group("100000000", 0, 9, 16), std::invalid_argument);
  EXPECT_THROW(bigint::parse_int_decimal("4294967296", 0, 10), std::invalid_argument);
  EXPECT_THROW(bigint::parse_group("1fZ", 0, 3, 16), std::invalid_argument);
  EXPECT_THROW(bigint::parse_group("12", 1, 1, 10), std::invalid_argument);
  EXPECT_EQ(bigint::uint64_to_string(UINT64_MAX, 2), std::string(64, '1'));
  EXPECT_EQ(bigint::uint64_to_string(0, 36), "0");
}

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

TEST(BigintConstructor, SignMagnitudeAndEmbeddedSignErrors) {
  EXPECT_THROW(bigint(2, jarray<std::uint32_t>{1}), std::invalid_argument);
  EXPECT_THROW(bigint(-2, jarray<std::uint32_t>{1}), std::invalid_argument);
  EXPECT_THROW(bigint(0, jarray<std::uint32_t>{1}), std::invalid_argument);
  EXPECT_EQ(bigint(1, jarray<std::uint32_t>{}).to_string(), "0");
  EXPECT_EQ(bigint(0, jarray<std::uint32_t>{}).to_string(), "0");
  EXPECT_EQ(bigint(1, jarray<std::uint32_t>{0, 0, 1}).to_string(), "1");
  EXPECT_THROW(bigint("+1+2"), std::invalid_argument);
  EXPECT_THROW(bigint("12-3"), std::invalid_argument);
  EXPECT_THROW(bigint("-", 10), std::invalid_argument);
  EXPECT_THROW(bigint("+", 16), std::invalid_argument);
  std::mt19937_64 rnd(1);
  EXPECT_THROW((bigint(1, 50, rnd)), std::runtime_error);
  EXPECT_THROW(bigint::probable_prime(1, rnd), std::runtime_error);
  EXPECT_THROW(bigint::random_bits(-1, rnd), std::invalid_argument);
  EXPECT_THROW(bigint::random_magnitude(-1, rnd), std::invalid_argument);
  EXPECT_EQ(bigint(0, rnd).to_string(), "0");
}

TEST(BigintConstructor, BytesMoveRadixAndWideStrings) {
  const jarray<std::uint8_t> bytes{1, 2};
  EXPECT_EQ(bigint(bytes, 2, 0).to_string(), "0");
  EXPECT_EQ(bigint(bytes, 1, 0).to_string(), "0");
  EXPECT_THROW(bigint(2, jarray<std::uint8_t>{1}, 0, 1), std::invalid_argument);
  EXPECT_THROW(bigint(0, jarray<std::uint8_t>{1}, 0, 1), std::invalid_argument);
  EXPECT_EQ(bigint(1, jarray<std::uint8_t>{0, 0}, 0, 2).to_string(), "0");
  EXPECT_EQ(bigint(-1, jarray<std::uint8_t>{0, 1}, 0, 2).to_string(), "-1");
  EXPECT_EQ(bigint(jarray<std::uint8_t>{0xff, 0xff, 0xff, 0xff}).to_string(), "-1");
  EXPECT_EQ(bigint(jarray<std::uint8_t>{0x80, 0, 0, 0}).to_string(), "-2147483648");
  EXPECT_EQ(bigint(jarray<std::uint8_t>{0, 0, 1}).to_string(), "1");
  EXPECT_EQ(bigint(jarray<std::uint8_t>{0xff}).to_string(), "-1");
  EXPECT_EQ(bigint(jarray<std::uint8_t>{0x80}).to_string(), "-128");

  jarray<std::uint32_t> negative_word{0x80000000u};
  EXPECT_EQ(bigint(std::move(negative_word)).to_string(), "-2147483648");
  jarray<std::uint32_t> empty_words;
  EXPECT_EQ(bigint(std::move(empty_words)).to_string(), "0");
  jarray<std::uint32_t> zero_words{0, 0};
  EXPECT_EQ(bigint(std::move(zero_words)).to_string(), "0");
  EXPECT_EQ(bigint(jarray<std::uint32_t>{0xffffffffu, 0xffffffffu}).to_string(), "-1");
  EXPECT_EQ(bigint(jarray<std::uint32_t>{0xffffffffu, 0u}).to_string(), "-4294967296");
  const auto positive_mag = bigint::make_positive_bytes(jarray<std::uint8_t>{0xff, 0xfe}, 0, 2);
  EXPECT_EQ(bigint(-1, positive_mag).to_string(), "-2");
  EXPECT_GT(bigint::make_positive_limbs(jarray<std::uint32_t>{0xffffffffu, 0u}).length(), 0);

  EXPECT_EQ(bigint("+0002", 10).to_string(), "2");
  EXPECT_EQ(bigint("-000", 16).to_string(), "0");
  EXPECT_EQ(bigint("FF", 16).to_string(), "255");
  EXPECT_EQ(bigint("255").to_string(1), "255");
  EXPECT_EQ(bigint("-255").to_string(99), "-255");

  const bigint huge = bigint::ONE.shift_left(32 * 30).add(bigint("12345"));
  EXPECT_EQ(bigint(huge.to_string()).compare_to(huge), 0);
  EXPECT_EQ(bigint(huge.negate().to_string(16), 16).compare_to(huge.negate()), 0);
}

TEST(BigintConstructor, ZeroWordsAllZeroDigitsAndLongComplement) {
  const jarray<std::uint32_t> empty_words;
  EXPECT_EQ(bigint(empty_words).to_string(), "0");
  EXPECT_EQ(bigint(std::int64_t{0}).to_string(), "0");
  EXPECT_EQ(bigint("0000", 1, 4).to_string(), "0");
  EXPECT_EQ(bigint("000123456789", -1, 12).to_string(), "-123456789");
  EXPECT_EQ(bigint("123456789", 1, 9).to_string(), "123456789");
  EXPECT_THROW(bigint::parse_int_decimal("12a", 0, 3), std::invalid_argument);
  EXPECT_EQ(bigint(jarray<std::uint8_t>{0xff, 0x00, 0x00, 0x00, 0x01}).to_string(), "-4294967295");
  EXPECT_EQ(bigint(jarray<std::uint8_t>{0x80, 0, 0, 0, 0}).to_string(), "-549755813888");
  std::mt19937_64 random(9);
  EXPECT_EQ(bigint::random_bits(0, random).length(), 0);
  EXPECT_GT(bigint::random_bits(20, random).length(), 0);
  EXPECT_EQ(bigint::random_bits(3, random).length(), 1);
}

TEST(BigintConstructor, TwosComplementPadding) {
  EXPECT_EQ(bigint(jarray<std::uint8_t>{0xff, 0xff, 0x00, 0x00, 0x00, 0x7f}).signum(), -1);
  EXPECT_EQ(bigint(jarray<std::uint8_t>{0xff, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04}).signum(), -1);
  EXPECT_EQ(bigint(jarray<std::uint8_t>{0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01}).signum(), -1);
  EXPECT_EQ(bigint(jarray<std::uint8_t>{0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01}).signum(), -1);
  EXPECT_EQ(bigint(jarray<std::uint8_t>{0xff, 0x80, 0x00, 0x00, 0x00}).compare_to(bigint("-2147483648")), 0);
  EXPECT_EQ(bigint::ZERO.to_string(16), "0");
  EXPECT_EQ(bigint("255").to_string(16), "ff");
  EXPECT_EQ(bigint("-255").to_string(16), "-ff");
}

}  // namespace
