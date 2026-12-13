#include <gtest/gtest.h>

#include <decimal/decimal.h>

#include <cstdint>
#include <random>
#include <string>

namespace {

TEST(BigintInternal, RepresentationHelpers) {
  const bigint value("18446744073709551617");
  EXPECT_TRUE(value.compare_magnitude(bigint("18446744073709551616")) > 0);
  EXPECT_TRUE(value.compare_magnitude(INT64_MAX) > 0);
  EXPECT_TRUE(value.is_odd());
  EXPECT_FALSE(value.is_even());
  EXPECT_EQ(value.int_length(), 3);
  EXPECT_EQ(value.sign_bit(), 0);
  EXPECT_EQ(bigint("-1").sign_int(), UINT32_MAX);
  EXPECT_EQ(value.get_int(0), UINT32_C(1));
  EXPECT_EQ(value.get_int(2), UINT32_C(1));
  EXPECT_EQ(value.first_nonzero_int_num(), 0);
  EXPECT_EQ(value.get_lower(1).to_string(), "1");
  EXPECT_EQ(value.get_upper(1).to_string(), "4294967296");
  EXPECT_EQ(bigint("123456789").exact_divide_by3().to_string(), "41152263");
  EXPECT_EQ(bigint::uint64_to_string(UINT64_MAX, 16), "ffffffffffffffff");
  EXPECT_EQ(bigint::digit('z', 36), 35);
  EXPECT_EQ(bigint::digit('z', 10), -1);
}

TEST(BigintInternal, ArrayHelpers) {
  const jarray<std::uint32_t> leading{UINT32_C(0), UINT32_C(0), UINT32_C(5)};
  EXPECT_EQ(bigint::strip_leading_zero_limbs(leading).length(), 1);
  EXPECT_EQ(bigint::trusted_strip_leading_zero_limbs(leading).length(), 1);
  EXPECT_EQ(bigint::from_twos_complement(jarray<std::uint32_t>{UINT32_MAX}).to_string(), "-1");

  jarray<std::uint32_t> increment{UINT32_MAX};
  increment = bigint::java_increment(std::move(increment));
  EXPECT_EQ(increment.length(), 2);
  EXPECT_EQ(increment[0], UINT32_C(1));
  EXPECT_EQ(increment[1], UINT32_C(0));

  const jarray<std::uint32_t> x{UINT32_C(2)};
  EXPECT_EQ(bigint::multiply_by_int(x, UINT32_C(3), 1).to_string(), "6");
  EXPECT_EQ(bigint(1, bigint::add_magnitude(x, UINT64_C(5))).to_string(), "7");
  EXPECT_EQ(bigint(1, bigint::subtract_magnitude(UINT64_C(9), x)).to_string(), "7");
  EXPECT_THROW(bigint::check_from_index_size(2, 1, 2), std::out_of_range);
  bigint("1").check_range();
  EXPECT_THROW(bigint::report_overflow(), std::runtime_error);
}

TEST(BigintInternal, RandomAndMutableHelpers) {
  std::mt19937_64 random(UINT64_C(0xdec1a1));
  EXPECT_EQ(bigint::random_bits(0, random).length(), 0);
  EXPECT_TRUE(bigint::random_magnitude(65, random).length() <= 3);
  EXPECT_TRUE(bigint::random_bigint(96, random).bit_length() <= 96);

  mutable_bigint mutable_value = bigint("12345678901234567890").to_mutable();
  EXPECT_EQ(bigint::from_mutable(std::move(mutable_value), -1).to_string(), "-12345678901234567890");
}

TEST(BigintInternal, AlgorithmHelpers) {
  EXPECT_EQ(bigint("5").odd_mod_pow(bigint("117"), bigint("19")).to_string(), "1");
  EXPECT_EQ(bigint("255").mod2(5).to_string(), "31");
  EXPECT_EQ(bigint("3").mod_pow2(bigint("5"), 8).to_string(), "243");
  EXPECT_EQ(bigint::jacobi_symbol(5, bigint("11")), 1);
  EXPECT_TRUE(bigint("104729").passes_miller_rabin(8));
  EXPECT_TRUE(bigint("104729").prime_to_certainty(50));
  EXPECT_EQ(bigint("12345678901234567890").mod_small_prime_product(), UINT64_C(115958090967720));
}

}  // namespace
