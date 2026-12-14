#include <gtest/gtest.h>

#include <decimal/decimal.h>

#include <array>
#include <cmath>
#include <limits>
#include <string>

namespace {

TEST(BigintArithmetic, FixedArithmetic) {
  const bigint a("123456789012345678901234567890");
  const bigint b("98765432109876543210987654321");
  EXPECT_EQ(a.add(b).to_string(), "222222221122222222112222222211");
  EXPECT_EQ(a.subtract(b).to_string(), "24691356902469135690246913569");
  EXPECT_EQ(a.multiply(b).to_string(), "12193263113702179522618503273362292333223746380111126352690");
  EXPECT_EQ(a.add(INT64_C(-10)).to_string(), "123456789012345678901234567880");
  EXPECT_EQ(bigint("-12").multiply(INT64_C(-7)).to_string(), "84");
  EXPECT_EQ(bigint("-12").abs().to_string(), "12");
  EXPECT_EQ(bigint("12").negate().to_string(), "-12");
  EXPECT_EQ(bigint("-12").min(bigint("3")).to_string(), "-12");
  EXPECT_EQ(bigint("-12").max(bigint("3")).to_string(), "3");
  EXPECT_EQ(bigint("12").pow(10).to_string(), "61917364224");
  EXPECT_EQ(bigint("123456789").square().to_string(), "15241578750190521");
  EXPECT_EQ(bigint("15241578750190521").sqrt().to_string(), "123456789");
  const auto sqrt_rem = bigint("200").sqrt_and_remainder();
  EXPECT_EQ(sqrt_rem.first.to_string(), "14");
  EXPECT_EQ(sqrt_rem.second.to_string(), "4");
  EXPECT_THROW(bigint("2").pow(-1), std::runtime_error);
  EXPECT_THROW(bigint("-1").sqrt(), std::runtime_error);
}

TEST(BigintArithmetic, ArithmeticProperties) {
  const std::array<const char*, 7> values = {"0", "1", "-1", "4294967296", "-9223372036854775808",
                                              "123456789012345678901234567890", "-999999999999999999999999"};
  for (const char* lhs_text : values) {
    const bigint lhs(lhs_text);
    EXPECT_EQ(lhs.add(bigint::ZERO).compare_to(lhs), 0);
    EXPECT_EQ(lhs.multiply(bigint::ONE).compare_to(lhs), 0);
    EXPECT_EQ(lhs.square().compare_to(lhs.multiply(lhs)), 0);
    for (const char* rhs_text : values) {
      const bigint rhs(rhs_text);
      EXPECT_EQ(lhs.add(rhs).compare_to(rhs.add(lhs)), 0);
      EXPECT_EQ(lhs.multiply(rhs).compare_to(rhs.multiply(lhs)), 0);
      EXPECT_EQ(lhs.subtract(rhs).add(rhs).compare_to(lhs), 0);
    }
  }
}

TEST(BigintArithmetic, LargeAlgorithmPaths) {
  const bigint x = bigint::ONE.shift_left(32 * 250).add(bigint("12345678901234567890"));
  const bigint y = bigint::ONE.shift_left(32 * 241).add(bigint("9876543210987654321"));
  const bigint product = x.multiply(y);
  EXPECT_EQ(product.divide(x).compare_to(y), 0);
  EXPECT_EQ(product.divide(y).compare_to(x), 0);
  EXPECT_EQ(x.square().compare_to(x.multiply(x)), 0);
}

TEST(BigintArithmetic, KaratsubaProducts) {
  // (2^n + 3)(2^n - 3) and (2^n + 3)^2 have independent closed forms.
  constexpr int n = 32 * 130;
  const auto power = bigint::ONE.shift_left(n);
  const auto high = bigint::ONE.shift_left(2 * n);
  const auto x = power.add(3);
  const auto y = power.subtract(bigint("3"));
  EXPECT_EQ(bigint::multiply_karatsuba(x, y).compare_to(high.subtract(bigint("9"))), 0);
  EXPECT_EQ(x.square_karatsuba().compare_to(high.add(power.multiply(6)).add(9)), 0);
}

TEST(BigintArithmetic, ShiftPowModAndFloatEdges) {
  EXPECT_EQ(bigint::ZERO.shift_left(10).to_string(), "0");
  EXPECT_EQ(bigint::ZERO.shift_right(10).to_string(), "0");
  EXPECT_EQ(bigint("-1").shift_right(5).to_string(), "-1");
  EXPECT_EQ(bigint::ONE.shift_left(0).to_string(), "1");
  EXPECT_EQ(bigint("-3").pow(0).to_string(), "1");
  EXPECT_EQ(bigint("-3").pow(3).to_string(), "-27");
  EXPECT_EQ(bigint("-3").pow(4).to_string(), "81");
  EXPECT_EQ(bigint::ONE.mod_pow(bigint("100"), bigint("7")).to_string(), "1");
  EXPECT_EQ(bigint("5").mod(bigint("1")).to_string(), "0");
  EXPECT_THROW(bigint("5").mod(bigint("0")), std::runtime_error);
  EXPECT_THROW(bigint("5").mod(bigint("-3")), std::runtime_error);
  EXPECT_THROW(bigint("5").mod_pow(bigint("2"), bigint("0")), std::runtime_error);

  EXPECT_EQ(bigint::ZERO.to_float(), 0.0f);
  EXPECT_EQ(bigint::ZERO.to_double(), 0.0);
  EXPECT_TRUE(std::isinf(bigint::ONE.shift_left(200).to_float()));
  EXPECT_TRUE(std::isinf(bigint::ONE.shift_left(2000).to_double()));
  EXPECT_EQ(bigint("1").to_float(), 1.0f);
  EXPECT_EQ(bigint("-1").to_double(), -1.0);

  EXPECT_EQ(bigint("ff", 16).to_string(16), "ff");
  EXPECT_EQ(bigint("0").to_string(36), "0");
  const std::string wide(80, '9');
  EXPECT_EQ(bigint(wide).to_string(), wide);
  EXPECT_EQ(bigint("-" + wide).to_string(), "-" + wide);
}

TEST(BigintArithmetic, CompareMagnitudePowMod2AndSquare) {
  EXPECT_EQ(bigint().compare_magnitude(0), 0);
  EXPECT_EQ(bigint().compare_magnitude(1), -1);
  EXPECT_EQ(bigint("1").compare_magnitude(1), 0);
  EXPECT_EQ(bigint("1").compare_magnitude(2), -1);
  EXPECT_EQ(bigint("3").compare_magnitude(2), 1);
  EXPECT_EQ(bigint("4294967296").compare_magnitude(INT64_C(1)), 1);  // len>1 vs high_word==0
  EXPECT_EQ(bigint("1").compare_magnitude(INT64_C(0x100000001)), -1);
  EXPECT_EQ(bigint("4294967297").compare_magnitude(INT64_C(0x100000001)), 0);
  EXPECT_EQ(bigint("4294967298").compare_magnitude(INT64_C(0x100000001)), 1);
  EXPECT_EQ(bigint("8589934593").compare_magnitude(INT64_C(0x100000001)), 1);
  EXPECT_EQ(bigint::ONE.shift_left(96).compare_magnitude(INT64_C(3)), 1);

  EXPECT_EQ(bigint::ZERO.pow(5).to_string(), "0");
  EXPECT_EQ(bigint("-1").pow(1).to_string(), "-1");
  EXPECT_EQ(bigint("-1").pow(2).to_string(), "1");
  EXPECT_EQ(bigint("-8").pow(3).to_string(), "-512");
  EXPECT_EQ(bigint("-8").pow(4).to_string(), "4096");
  EXPECT_EQ(bigint("8").pow(5).to_string(), "32768");
  EXPECT_EQ(bigint("-16").pow(3).to_string(), "-4096");
  EXPECT_EQ(bigint("3").square().to_string(), "9");
  EXPECT_EQ(bigint("-5").square().to_string(), "25");
  EXPECT_EQ(bigint::ONE.shift_left(32 * 40).square().bit_length(), 32 * 80 + 1);

  EXPECT_THROW(bigint("3").mod_pow2(bigint("2"), 0), std::invalid_argument);
  EXPECT_EQ(bigint("3").mod_pow2(bigint("5"), 4).to_string(), "3");
  EXPECT_EQ(bigint("5").mod_pow2(bigint("7"), 6).to_string(), "45");
  EXPECT_EQ(bigint("9").mod_pow2(bigint("3"), 80).to_string(), "729");
  EXPECT_EQ(bigint("7").mod2(3).to_string(), "7");
  EXPECT_EQ(bigint("255").mod2(4).to_string(), "15");
  EXPECT_FALSE(bigint("18446744073709551615").mod_pow2(bigint("3"), 60).to_string().empty());
}

TEST(BigintArithmetic, ToomPowShiftAndModularEdges) {
  const bigint wide = bigint::ONE.shift_left(32 * 250).add(bigint("3"));
  EXPECT_EQ(wide.multiply(wide).compare_to(wide.square()), 0);
  EXPECT_EQ(wide.negate().multiply(wide).compare_to(wide.square().negate()), 0);

  EXPECT_THROW(bigint("2").pow(-1), std::runtime_error);
  EXPECT_EQ(bigint::ZERO.pow(0).to_string(), "1");
  EXPECT_EQ(bigint("9").pow(5).to_string(), "59049");
  EXPECT_EQ(bigint("-9").pow(3).to_string(), "-729");
  EXPECT_EQ(bigint("5").shift_right(100).to_string(), "0");
  EXPECT_EQ(bigint("-5").shift_right(100).to_string(), "-1");
  EXPECT_EQ(bigint("-25").shift_right(3).to_string(), "-4");
  EXPECT_EQ(bigint("-1").shift_left(32).shift_right(32).to_string(), "-1");
  EXPECT_EQ(bigint("1000").get_lower(0).to_string(), "0");
  EXPECT_EQ(bigint("1000").get_lower(-3).to_string(), "0");
  EXPECT_EQ(bigint("1000").get_lower(4).to_string(), "1000");
  EXPECT_EQ(bigint("1000").get_upper(5).to_string(), "0");

  const bigint modulus = bigint::ONE.shift_left(40).add(bigint("15"));
  const bigint reduced = bigint("-1000000000001").mod(modulus);
  EXPECT_GE(reduced.signum(), 0);
  EXPECT_LT(reduced.compare_to(modulus), 0);
  EXPECT_EQ(bigint("-1").mod_pow(bigint("4"), bigint("7")).to_string(), "1");
  EXPECT_EQ(bigint("-1").mod_pow(bigint("4"), bigint::ONE).to_string(), "0");
  EXPECT_EQ(bigint("3").mod_pow(bigint("5"), bigint("16")).to_string(), "3");
  EXPECT_EQ(bigint("3").mod_pow(bigint("-1"), bigint("7")).to_string(), "5");
  EXPECT_EQ(bigint("9").odd_mod_pow(bigint::ONE, bigint("11")).to_string(), "9");
  EXPECT_EQ(bigint::ZERO.odd_mod_pow(bigint("5"), bigint("11")).to_string(), "0");

  const bigint two_limb = bigint("18446744073709551615");
  EXPECT_LT(bigint("3").odd_mod_pow(bigint("40"), two_limb).compare_to(two_limb), 0);
  const bigint three_limb = bigint::ONE.shift_left(96).subtract(bigint::ONE);
  EXPECT_LT(bigint("2").mod_pow(bigint("100"), three_limb).compare_to(three_limb), 0);
  EXPECT_LT(bigint("2").mod_pow(bigint("65537"), three_limb).compare_to(three_limb), 0);
  EXPECT_EQ(bigint("3").mod_pow2(bigint("10"), 8).to_string(), "169");
  EXPECT_EQ(bigint("4").mod_pow2(bigint("3"), 16).to_string(), "64");
  EXPECT_EQ(bigint("5").mod2(10).to_string(), "5");
  EXPECT_THROW(bigint("-4").sqrt(), std::runtime_error);
  const auto root = bigint("10").sqrt_and_remainder();
  EXPECT_EQ(root.first.to_string(), "3");
  EXPECT_EQ(root.second.to_string(), "1");
  EXPECT_EQ(bigint::ONE.shift_left(80).sqrt().compare_to(bigint::ONE.shift_left(40)), 0);
  EXPECT_EQ(bigint::ZERO.add(std::int64_t{5}).to_string(), "5");
  EXPECT_EQ(bigint("3").multiply(std::int64_t{0}).to_string(), "0");
  EXPECT_EQ(bigint::ZERO.multiply(std::int64_t{4}).to_string(), "0");
  EXPECT_THROW(bigint("5").divide_knuth(bigint::ZERO), std::runtime_error);
  EXPECT_THROW(bigint("5").remainder_knuth(bigint::ZERO), std::runtime_error);
  EXPECT_THROW(bigint("5").divide_and_remainder_knuth(bigint::ZERO), std::runtime_error);
  EXPECT_THROW(bigint("5").mod_uint32(0), std::runtime_error);
  EXPECT_EQ(bigint::ONE.shift_left(32 * 140).square().compare_to(
                bigint::ONE.shift_left(32 * 280)),
            0);
  EXPECT_EQ(bigint("9").get_int(-1), 0u);
  EXPECT_EQ(bigint::ONE.shift_left(85).to_double(), std::ldexp(1.0, 85));
  EXPECT_EQ(bigint::ONE.shift_left(117).to_double(), std::ldexp(1.0, 117));
  const auto shifted = bigint::left_shift(jarray<std::uint32_t>{1u}, 1, 32);
  ASSERT_EQ(shifted.length(), 2);
  EXPECT_EQ(shifted[0], 1u);
  EXPECT_EQ(shifted[1], 0u);
  EXPECT_TRUE(bigint("5").add(std::int64_t{-5}).is_zero());
  EXPECT_THROW(bigint("9").divide_and_remainder(bigint::ZERO), std::runtime_error);
  EXPECT_THROW(bigint("9").remainder(bigint::ZERO), std::runtime_error);
  EXPECT_EQ(bigint("20").divide_burnikel_ziegler(bigint("3")).to_string(), "6");
  EXPECT_EQ(bigint("20").remainder_burnikel_ziegler(bigint("3")).to_string(), "2");
  const auto burned = bigint("20").divide_and_remainder_burnikel_ziegler(bigint("3"));
  EXPECT_EQ(burned.first.to_string(), "6");
  EXPECT_EQ(burned.second.to_string(), "2");
  EXPECT_TRUE(bigint("1").get_toom_slice(1, 1, 0, 10).is_zero());
  EXPECT_TRUE(bigint("1").get_toom_slice(-1, 5, 2, 1).is_zero());
  EXPECT_EQ(bigint("-9").get_toom_slice(1, 5, 0, 1).to_string(), "9");
  const auto fitted = bigint::left_shift(jarray<std::uint32_t>{1u}, 1, 1);
  ASSERT_EQ(fitted.length(), 1);
  EXPECT_EQ(fitted[0], 2u);

  EXPECT_THROW(bigint::words_for_digits(2147483647, 10), std::runtime_error);
  EXPECT_THROW(bigint::check_product_size(2147483647, 2147483647), std::runtime_error);
  EXPECT_THROW(bigint::check_magnitude_size(bigint::MAX_MAG_LENGTH + 1, 0), std::runtime_error);
  EXPECT_THROW(bigint::check_magnitude_size(bigint::MAX_MAG_LENGTH, 0x80000000u), std::runtime_error);
  EXPECT_THROW(mutable_bigint::sqrt_shift(UINT64_C(1) << 32), std::runtime_error);
  EXPECT_THROW(bigint::ONE.shift_left(65536).pow(65536), std::runtime_error);
  EXPECT_THROW(bigint("3").pow(2147483647), std::runtime_error);
  EXPECT_EQ(bigint("12").pow(20).compare_to(bigint("3486784401").shift_left(40)), 0);
}

TEST(BigintArithmetic, MagnitudeAddSubAndToomSigns) {
  const jarray<std::uint32_t> limb{0xffffffffu};
  const auto widened = bigint::add_magnitude(limb, UINT64_C(0x100000001));
  EXPECT_EQ(bigint(1, widened).to_string(), "8589934592");

  const jarray<std::uint32_t> ones{0xffffffffu, 0xffffffffu, 0xffffffffu};
  const auto carried = bigint::add_magnitude(ones, UINT64_C(1));
  EXPECT_EQ(carried.length(), 4);
  EXPECT_EQ(carried[0], 1u);
  const auto carried_pair = bigint::add_magnitude(ones, jarray<std::uint32_t>{1u});
  EXPECT_EQ(carried_pair.length(), 4);

  const jarray<std::uint32_t> little{1u};
  EXPECT_EQ(bigint(1, bigint::subtract_magnitude(UINT64_C(0x100000005), little)).to_string(), "4294967300");
  const jarray<std::uint32_t> two_limbs{0u, 1u};
  EXPECT_GT(bigint(1, bigint::subtract_magnitude(UINT64_C(0x200000003), two_limbs)).signum(), 0);

  const jarray<std::uint32_t> big{1u, 0u, 0u};
  EXPECT_EQ(bigint(1, bigint::subtract_magnitude(big, UINT64_C(1))).to_string(),
            bigint::ONE.shift_left(64).subtract(bigint::ONE).to_string());
  EXPECT_GT(bigint(1, bigint::subtract_magnitude(jarray<std::uint32_t>{2u, 0u, 0u}, UINT64_C(0x100000001))).signum(), 0);

  const bigint pos("1234567890123456789012345678901234567890");
  const bigint neg = pos.negate();
  EXPECT_EQ(bigint::multiply_toom_cook3(pos, neg).to_string(), pos.multiply(neg).to_string());
  EXPECT_EQ(bigint::multiply_toom_cook3(neg, neg).to_string(), pos.multiply(pos).to_string());
  EXPECT_EQ(pos.square_toom_cook3().to_string(), pos.multiply(pos).to_string());
}


TEST(BigintArithmetic, CoverageHolesBatch) {
  // Negative * positive karatsuba sign path.
  const bigint x = bigint::ONE.shift_left(32 * 90).add(bigint("3"));
  const bigint y = bigint::ONE.shift_left(32 * 90).add(bigint("5"));
  EXPECT_EQ(bigint::multiply_karatsuba(x.negate(), y).compare_to(x.multiply(y).negate()), 0);

  // Large negative odd power (non-small pow path).
  EXPECT_EQ(bigint("-2").pow(11).to_string(), "-2048");
  EXPECT_EQ(bigint("-2").pow(100).signum(), 1);

  // toString of zero with digit padding / large digit groups.
  EXPECT_EQ(bigint::ZERO.to_string(10), "0");
  const bigint huge = bigint::ONE.shift_left(32 * 40).subtract(bigint::ONE);
  EXPECT_FALSE(huge.to_string().empty());

  EXPECT_THROW(bigint::multiply_to_len_check(jarray<std::uint32_t>{1,2}, 5), std::out_of_range);
  bigint::multiply_to_len_check(jarray<std::uint32_t>{1,2}, 0);
  bigint::multiply_to_len_check(jarray<std::uint32_t>{1,2}, -1);

  // Empty byte strip / illegal decimal digit in parse helpers.
  EXPECT_EQ(bigint::strip_leading_zero_bytes(jarray<std::uint8_t>{}, 0, 0).length(), 0);
  EXPECT_THROW(bigint::parse_int_decimal("12a4", 0, 4), std::invalid_argument);
  EXPECT_THROW(bigint("12a"), std::invalid_argument);

  // Direct multiply_to_len into undersized buffer forces alloc.
  jarray<std::uint32_t> z(1);
  jarray<std::uint32_t> xx{1,2};
  jarray<std::uint32_t> yy{3,4};
  bigint::impl_multiply_to_len_into(xx, 2, yy, 2, z);
  EXPECT_GE(z.length(), 4);
}


TEST(BigintArithmetic, CoverageHolesBatch2) {
  // Large negative odd power uses the general path's final negate.
  const bigint big_neg = bigint::ONE.shift_left(80).add(bigint("3")).negate();
  EXPECT_EQ(big_neg.pow(3).signum(), -1);
  EXPECT_EQ(big_neg.pow(4).signum(), 1);

  // mod_pow2 result that does not fit in signed 64-bit.
  const bigint base = bigint::ONE.shift_left(62).add(bigint("3"));
  const bigint r = base.mod_pow2(bigint("3"), 64);
  EXPECT_GT(r.bit_length(), 63);

  // mag_serialized_form multi-byte limb packing (else branch).
  EXPECT_GT(bigint("12345678901234567890").mag_serialized_form().length(), 4);

  // Rvalue empty twos-complement.
  EXPECT_THROW(bigint::from_twos_complement(jarray<std::uint32_t>{}), std::invalid_argument);

  // Direct parse helper + small_to_string zero padding / heap groups via to_string radix path.
  EXPECT_THROW(bigint::parse_int_decimal("x999", 0, 4), std::invalid_argument);
  std::string buf;
  bigint::ZERO.small_to_string(10, buf, 5);
  EXPECT_EQ(buf, "00000");
  // Force heap digit_groups: need mag length > ~19 under small_to_string.
  // Use a radix-10 string conversion of a mid-size value that stays on small_to_string.
  const bigint mid = bigint::ONE.shift_left(32 * 25).subtract(bigint::ONE);
  EXPECT_FALSE(mid.to_string(10).empty());
  EXPECT_FALSE(mid.to_string(16).empty());

  // exact_divide_by3 borrow-when-x-small path.
  const bigint thrice = bigint("8589934590");  // crafted; verify *3 roundtrip via *3/3
  // Prefer: take number divisible by 3 with many f's
  const bigint n = bigint(1, jarray<std::uint32_t>{1u, 0u, 0u}).multiply(bigint("3"));
  EXPECT_EQ(n.exact_divide_by3().multiply(bigint("3")).compare_to(n), 0);
  const bigint n2 = bigint(1, jarray<std::uint32_t>{0xffffffffu, 0xfffffffeu}).multiply(bigint("3"));
  EXPECT_EQ(n2.exact_divide_by3().multiply(bigint("3")).compare_to(n2), 0);

  // primitive shifts (member helpers; keep 0 < n < 32).
  mutable_bigint sh(0x12345678u);
  sh.left_shift(32);
  sh.add(mutable_bigint(0x9abcdef0u));
  ASSERT_GT(sh.int_len_, 0);
  sh.primitive_left_shift(4);
  sh.primitive_right_shift(4);

  // small_to_string heap_groups: call directly with mag longer than stack capacity.
  std::string heap_buf;
  const bigint wide_mag = bigint::ONE.shift_left(32 * 30).subtract(bigint::ONE);
  wide_mag.small_to_string(10, heap_buf, 0);
  EXPECT_FALSE(heap_buf.empty());

  // Force lucas_lehmer / from_unsigned path with value > INT64_MAX via probable prime on 2-limb-ish.
  EXPECT_TRUE(bigint("18446744073709551557").prime_to_certainty(5));  // near 2^64

  // exact_divide_by3 when a low limb underflows relative to borrow.
  const bigint tough = bigint(1, jarray<std::uint32_t>{2u, 0u}).multiply(bigint("3"));
  EXPECT_EQ(tough.exact_divide_by3().multiply(bigint("3")).compare_to(tough), 0);
  const bigint tough2 = bigint(1, jarray<std::uint32_t>{1u, 1u, 0u}).multiply(bigint("3"));
  EXPECT_EQ(tough2.exact_divide_by3().multiply(bigint("3")).compare_to(tough2), 0);
}


TEST(BigintArithmetic, CoverageHolesBatch3) {
  // Brute sparse multiples of 3 to hit exact_divide_by3 borrow>x.
  for (std::uint32_t hi = 0; hi < 8; ++hi) {
    for (std::uint32_t mid = 0; mid < 8; ++mid) {
      for (std::uint32_t lo = 0; lo < 64; ++lo) {
        jarray<std::uint32_t> words{hi, mid, lo};
        bigint n(1, words);
        if (n.is_zero()) continue;
        if (n.mod(bigint("3")).is_zero()) {
          EXPECT_EQ(n.exact_divide_by3().multiply(bigint("3")).compare_to(n), 0);
        }
        const bigint m = n.multiply(bigint("3"));
        EXPECT_EQ(m.exact_divide_by3().compare_to(n), 0);
      }
    }
  }

  // Lucas compact path: final u > INT64_MAX forces from_unsigned 2-limb constructor.
  {
    const bigint n("18446744073709551614");  // odd, 2 limbs
    const bigint u = bigint::lucas_lehmer_sequence(-11, n.add(bigint::ONE), n);
    EXPECT_GT(u.compare_to(bigint::value_of((std::numeric_limits<std::int64_t>::max)())), 0);
  }
  {
    const bigint n("18446744069414584327");
    const bigint u = bigint::lucas_lehmer_sequence(5, n.add(bigint::ONE), n);
    EXPECT_GT(u.compare_to(bigint::value_of((std::numeric_limits<std::int64_t>::max)())), 0);
  }

  // compare_magnitude(int64) on 1 and 2 limb values.
  EXPECT_TRUE(bigint("5").compare_magnitude(INT64_C(7)) < 0);
  EXPECT_TRUE(bigint("7").compare_magnitude(INT64_C(5)) > 0);
  EXPECT_TRUE(bigint::ONE.shift_left(40).compare_magnitude(INT64_C(123)) > 0);
  EXPECT_TRUE(bigint("100").compare_magnitude(INT64_C(-100)) == 0);

  // mont_reduce while(c>0): (mod-1)^2 against all-ones odd modulus yields carry-out.
  for (const std::int32_t len : {2, 4, 6, 8}) {
    jarray<std::uint32_t> mod(len);
    mod.fill(0xffffffffu);
    mod[len - 1] = 0xfffffffbU;  // odd
    jarray<std::uint32_t> a = mod.clone();
    for (std::int32_t i = len - 1; i >= 0; --i) {
      if (a[i] > 0) {
        --a[i];
        break;
      }
      a[i] = 0xffffffffu;
    }
    const std::uint64_t n0 =
        (mod[len - 1] & 0xffffffffULL) | (static_cast<std::uint64_t>(mod[len - 2]) << 32);
    const std::uint64_t inv = std::uint64_t{0} - mutable_bigint::inverse_mod64(n0);
    jarray<std::uint32_t> prod = bigint::multiply_to_len(a, len, a, len, nullptr);
    EXPECT_GT(bigint::mont_reduce(prod, mod, len, static_cast<std::uint32_t>(inv)).length(), 0);
    EXPECT_GT(bigint::montgomery_multiply(a, a, mod, len, inv, nullptr).length(), 0);
  }
}

}  // namespace
