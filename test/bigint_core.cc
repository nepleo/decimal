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

TEST(BigintInternal, MontgomeryThresholdAndSquareChecks) {
  constexpr std::int32_t len = 514;
  jarray<std::uint32_t> wide_left(len);
  jarray<std::uint32_t> wide_right(len);
  jarray<std::uint32_t> wide_modulus(len);
  wide_left[len - 1] = 3;
  wide_right[len - 1] = 5;
  wide_modulus[0] = 1;
  wide_modulus[len - 1] = 1;
  const std::uint64_t wide_n0 =
      (wide_modulus[len - 1] & 0xffffffffULL) | (static_cast<std::uint64_t>(wide_modulus[len - 2]) << 32);
  const std::uint64_t wide_inv = std::uint64_t(0) - mutable_bigint::inverse_mod64(wide_n0);
  EXPECT_GT(bigint::montgomery_multiply(wide_left, wide_right, wide_modulus, len, wide_inv, nullptr).length(), 0);
  EXPECT_GT(bigint::montgomery_square(wide_left, wide_modulus, len, wide_inv, nullptr).length(), 0);

  const jarray<std::uint32_t> odd_len{1, 2, 3};
  EXPECT_THROW(bigint::montgomery_multiply(odd_len, odd_len, odd_len, 3, wide_inv, nullptr), std::invalid_argument);

  const jarray<std::uint32_t> words{1, 2, 3, 4};
  const jarray<std::uint32_t> square_buf(4);
  EXPECT_THROW(bigint::impl_square_to_len_checks(words, 0, square_buf, 1), std::invalid_argument);
  EXPECT_THROW(bigint::impl_square_to_len_checks(words, 5, square_buf, 1), std::invalid_argument);
  EXPECT_THROW(bigint::impl_square_to_len_checks(words, 3, square_buf, 4), std::invalid_argument);
  EXPECT_THROW(bigint::impl_square_to_len_checks(words, 1, square_buf, 0), std::invalid_argument);
  EXPECT_THROW(bigint::impl_square_to_len_checks(words, 1, square_buf, 8), std::invalid_argument);
  EXPECT_EQ(bigint::bit_length(jarray<std::uint32_t>{}, 0), 0);
  EXPECT_TRUE(bigint::from_mutable(mutable_bigint(), 1).is_zero());

  jarray<std::uint32_t> same_a{1u, 2u, 3u, 4u};
  EXPECT_EQ(bigint::int_array_cmp_to_len(same_a, same_a, 4), 0);
  jarray<std::uint32_t> buffer(4);
  const jarray<std::uint32_t> small_left{0, 3};
  const jarray<std::uint32_t> small_right{0, 5};
  const jarray<std::uint32_t> small_modulus{0, 7};
  const std::uint64_t small_inv = std::uint64_t(0) - mutable_bigint::inverse_mod64(small_modulus[1]);
  EXPECT_GT(bigint::montgomery_multiply(small_left, small_right, small_modulus, 2, small_inv, &buffer).length(), 0);
  jarray<std::uint32_t> short_buf(1);
  EXPECT_THROW(bigint::montgomery_multiply(small_left, small_right, small_modulus, 2, small_inv, &short_buf),
               std::invalid_argument);
  EXPECT_THROW(bigint::mul_add(buffer, small_left, -1, 1, 1), std::invalid_argument);
  EXPECT_THROW(bigint::mul_add(buffer, small_left, 0, 8, 1), std::invalid_argument);

  jarray<std::uint32_t> wide_in{1u, 2u, 3u, 4u};
  jarray<std::uint32_t> narrow_out(2);
  EXPECT_THROW(bigint::mul_add(narrow_out, wide_in, 5, 1, 1), std::invalid_argument);
  EXPECT_THROW(bigint::mul_add(narrow_out, wide_in, 0, 3, 1), std::invalid_argument);
  jarray<std::uint32_t> saturated{0xffffffffu, 0xffffffffu};
  EXPECT_EQ(bigint::add_one(saturated, 0, 1, 1), 1u);
  jarray<std::uint32_t> one_word{0xffffffffu};
  EXPECT_EQ(bigint::add_one(one_word, 0, 0, 1), 1u);
  EXPECT_THROW(bigint::montgomery_multiply(jarray<std::uint32_t>{}, jarray<std::uint32_t>{}, jarray<std::uint32_t>{}, 0,
                                           1, nullptr),
               std::invalid_argument);
  EXPECT_THROW(bigint::value_of(jarray<std::uint32_t>{}), std::invalid_argument);
  const jarray<std::uint32_t> empty_words;
  EXPECT_THROW(bigint::value_of(empty_words), std::invalid_argument);
  EXPECT_THROW(bigint::from_twos_complement(empty_words), std::invalid_argument);

  // Keep operands strictly below the odd modulus; oversized limbs can hang mont_reduce.
  const jarray<std::uint32_t> left{0u, 3u};
  const jarray<std::uint32_t> right{0u, 5u};
  const jarray<std::uint32_t> mid_mod{1u, 0xffffffffu};   // odd, no leading zero
  const jarray<std::uint32_t> high_mod{2u, 0xfffffffu};  // even high limb, odd low
  const auto mont = [](const jarray<std::uint32_t>& mod) {
    const std::uint64_t n0 = (mod[mod.length() - 1] & 0xffffffffULL) |
                             (static_cast<std::uint64_t>(mod[mod.length() - 2]) << 32);
    return std::uint64_t(0) - mutable_bigint::inverse_mod64(n0);
  };
  jarray<std::uint32_t> into(4);
  const jarray<std::uint32_t> mid_left{0u, 3u};
  const jarray<std::uint32_t> mid_right{0u, 5u};
  EXPECT_GT(bigint::montgomery_multiply(mid_left, mid_right, mid_mod, 2, mont(mid_mod), &into).length(), 0);
  EXPECT_GT(bigint::montgomery_square(mid_left, high_mod, 2, mont(high_mod), nullptr).length(), 0);
  bigint::montgomery_multiply_into(mid_left, mid_right, mid_mod, 2, mont(mid_mod), into);
  bigint::montgomery_square_into(mid_left, high_mod, 2, mont(high_mod), into);
  EXPECT_EQ(into.length(), 4);

  // Multi-limb odd_mod_pow hits Montgomery sliding-window / into paths.
  const bigint odd_mod = bigint::ONE.shift_left(96).add(bigint("17"));
  EXPECT_EQ(bigint("3").mod_pow(bigint("100"), odd_mod).compare_to(bigint("3").pow(100).mod(odd_mod)), 0);
  const bigint wider_mod = bigint::ONE.shift_left(64).add(bigint("19"));
  EXPECT_EQ(bigint("5").odd_mod_pow(bigint("257"), wider_mod).compare_to(bigint("5").pow(257).mod(wider_mod)), 0);
}

}  // namespace
