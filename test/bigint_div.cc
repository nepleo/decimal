#include <gtest/gtest.h>

#include <decimal/decimal.h>

#include <array>

namespace {

void check_division(const bigint& dividend, const bigint& divisor) {
  const auto qr = dividend.divide_and_remainder(divisor);
  EXPECT_EQ(qr.first.multiply(divisor).add(qr.second).compare_to(dividend), 0);
  EXPECT_TRUE(qr.second.abs().compare_to(divisor.abs()) < 0);
  EXPECT_TRUE(qr.second.is_zero() || qr.second.signum() == dividend.signum());
  EXPECT_EQ(dividend.divide(divisor).compare_to(qr.first), 0);
  EXPECT_EQ(dividend.remainder(divisor).compare_to(qr.second), 0);
}

TEST(BigintDivision, FixedDivision) {
  const bigint dividend("123456789012345678901234567890");
  const bigint divisor("9876543210");
  EXPECT_EQ(dividend.divide(divisor).to_string(), "12499999887343749990");
  EXPECT_EQ(dividend.remainder(divisor).to_string(), "1562499990");
  check_division(dividend, divisor);
  check_division(dividend.negate(), divisor);
  check_division(dividend, divisor.negate());
  check_division(dividend.negate(), divisor.negate());
  EXPECT_THROW(dividend.divide(bigint::ZERO), std::runtime_error);
}

TEST(BigintDivision, KnuthAndBurnikelZiegler) {
  const bigint small_divisor = bigint::ONE.shift_left(255).add(bigint("123456789"));
  const bigint small_dividend = small_divisor.multiply(bigint("9876543210123456789")).add(bigint("7654321"));
  check_division(small_dividend, small_divisor);
  EXPECT_EQ(small_dividend.divide_knuth(small_divisor).to_string(), "9876543210123456789");
  EXPECT_EQ(small_dividend.remainder_knuth(small_divisor).to_string(), "7654321");
  const auto small_qr = small_dividend.divide_and_remainder_knuth(small_divisor);
  EXPECT_EQ(small_qr.first.to_string(), "9876543210123456789");
  EXPECT_EQ(small_qr.second.to_string(), "7654321");

  const bigint large_divisor = bigint::ONE.shift_left(32 * 82).add(bigint::ONE.shift_left(100)).add(bigint("17"));
  const bigint quotient = bigint::ONE.shift_left(32 * 45).add(bigint("123456789"));
  const bigint remainder("987654321");
  const bigint large_dividend = large_divisor.multiply(quotient).add(remainder);
  const auto qr = large_dividend.divide_and_remainder_burnikel_ziegler(large_divisor);
  EXPECT_EQ(qr.first.compare_to(quotient), 0);
  EXPECT_EQ(qr.second.compare_to(remainder), 0);
  EXPECT_EQ(large_dividend.divide_burnikel_ziegler(large_divisor).compare_to(quotient), 0);
  EXPECT_EQ(large_dividend.remainder_burnikel_ziegler(large_divisor).compare_to(remainder), 0);
  check_division(large_dividend, large_divisor);
}

TEST(BigintDivision, QuotientDigitCorrection) {
  const bigint saturated = bigint::ONE.shift_left(64).subtract(bigint::ONE.shift_left(31)).shift_left(32);
  const bigint power = bigint::ONE.shift_left(63);
  check_division(saturated, power);

  const bigint wide = bigint("4294967295").shift_left(64);
  const bigint long_divisor = bigint::ONE.shift_left(63).add(bigint("4294967295"));
  check_division(wide, long_divisor);

  mutable_bigint dividend(wide);
  mutable_bigint quotient;
  const std::uint64_t divisor = (UINT64_C(1) << 63) + UINT64_C(0xffffffff);
  const std::uint64_t remainder = dividend.divide(divisor, quotient);
  const auto expected = wide.divide_and_remainder(long_divisor);
  EXPECT_EQ(quotient.to_bigint().compare_to(expected.first), 0);
  const jarray<std::uint32_t> remainder_words{static_cast<std::uint32_t>(remainder >> 32),
                                              static_cast<std::uint32_t>(remainder)};
  EXPECT_EQ(bigint(1, remainder_words).compare_to(expected.second), 0);

  mutable_bigint pow_a(1);
  pow_a.left_shift(32 * 8);
  mutable_bigint pow_b(1);
  pow_b.left_shift(32 * 4);
  mutable_bigint pow_q;
  EXPECT_TRUE(pow_a.divide_knuth(pow_b, pow_q).is_zero());
  EXPECT_EQ(pow_q.to_bigint().compare_to(bigint::ONE.shift_left(128)), 0);
}

TEST(BigintDivision, QhatSaturationAndDoubleCorrection) {
  // nh == dh after normalization => qhat = ~0U in Knuth / long magnitude.
  const bigint d = bigint::ONE.shift_left(63).add(bigint::ONE);  // 0x80000000_00000001
  const bigint n = bigint::ONE.shift_left(95).add(bigint::ONE.shift_left(64).subtract(bigint::ONE));
  check_division(n, d);

  mutable_bigint mq;
  const std::uint64_t rem = mutable_bigint(n).divide(d.to_long(), mq);
  const auto expected = n.divide_and_remainder(d);
  EXPECT_EQ(mq.to_bigint().compare_to(expected.first), 0);
  EXPECT_EQ(rem, expected.second.to_long());

  // Trigger estimate-product overcorrection (--qhat, possibly twice) via awkward limbs.
  const bigint awkward_d = bigint("8589934589");            // ~ 0x1_ffffffff-ish 2-limb friendly
  const bigint awkward_n = awkward_d.multiply(bigint("4294967295")).add(bigint("4294967294"));
  check_division(awkward_n, awkward_d);
  check_division(awkward_n.shift_left(32).add(bigint("7")), awkward_d.shift_left(32).add(bigint("3")));

  // Force mulsub borrow + divadd restore (qhat too large).
  const bigint restore_d = bigint::ONE.shift_left(32).add(bigint("2147483647"));
  const bigint restore_n = restore_d.multiply(bigint("4294967294")).add(restore_d.subtract(bigint::ONE));
  check_division(restore_n, restore_d);
  EXPECT_EQ(restore_n.divide_knuth(restore_d).multiply(restore_d).add(restore_n.remainder_knuth(restore_d)).compare_to(restore_n),
            0);
}

TEST(BigintDivision, BurnikelAddBackAndShortQuotientBuffer) {
  // a12 >= b1 saturates quotient to ones(n) and may need while(r < d) add-back.
  const bigint b2 = bigint::ONE.shift_left(32).add(bigint("5"));
  const bigint b1 = bigint::ONE.shift_left(32).add(bigint("7"));
  const bigint b = b1.shift_left(32).add(b2);
  const bigint& a12 = b1;  // equal high half => saturated q
  const bigint a = a12.shift_left(32).add(bigint("3")).shift_left(32).add(bigint("9"));
  mutable_bigint q3;
  mutable_bigint r3 = a.to_mutable().divide3n2n(b.to_mutable(), q3);
  EXPECT_EQ(q3.to_bigint().multiply(b).add(r3.to_bigint()).compare_to(a), 0);

  // Another saturated 3n/2n with low half that forces add-back iterations.
  mutable_bigint numer;
  numer.ones(8);
  mutable_bigint denom;
  denom.ones(4);
  denom.set_int(3, 1);  // make b2 small relative to saturated path
  mutable_bigint qs;
  mutable_bigint rs = numer.divide3n2n(denom, qs);
  EXPECT_EQ(qs.to_bigint().multiply(denom.to_bigint()).add(rs.to_bigint()).compare_to(numer.to_bigint()), 0);

  // Empty quotient buffer on equal divide_knuth / one-word paths.
  mutable_bigint empty;
  empty.value_ = jarray<std::uint32_t>();
  mutable_bigint same(42);
  same.divide_knuth(same, empty);
  EXPECT_EQ(empty.to_long(), 1u);
  empty.value_ = jarray<std::uint32_t>();
  EXPECT_EQ(mutable_bigint(7).divide(UINT64_C(3), empty), 1u);
}

}  // namespace
