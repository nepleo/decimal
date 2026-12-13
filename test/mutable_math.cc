#include <decimal/decimal.h>
#include <gtest/gtest.h>

TEST(MutableBigintArithmetic, InPlaceDifference) {
  mutable_bigint a(4), b(12);
  EXPECT_EQ(a.difference(b), -1);
  EXPECT_EQ(b.to_long(), 8u);
  EXPECT_EQ(b.difference(a), 1);
  EXPECT_EQ(b.to_long(), 4u);
  EXPECT_EQ(a.difference(b), 0);
  EXPECT_EQ(a.to_long(), 4u);
}

TEST(MutableBigintArithmetic, DivisionWorkspaces) {
  mutable_bigint dividend(bigint("12884901895"));
  mutable_bigint quotient, remainder;
  EXPECT_EQ(dividend.divide(UINT64_C(4294967297), quotient, remainder), 4u);
  EXPECT_EQ(quotient.to_long(), 3u);
  EXPECT_EQ(remainder.to_long(), 4u);
  EXPECT_EQ(dividend.divide(10, quotient, remainder), 5u);
  EXPECT_EQ(quotient.to_long(), 1288490189u);
  EXPECT_THROW(dividend.divide(0, quotient, remainder), std::runtime_error);
}

TEST(MutableBigintArithmetic, DivisionCorrectionPropagatesCarry) {
  mutable_bigint workspace;
  jarray<std::uint32_t> words{11, UINT32_MAX, UINT32_MAX};
  EXPECT_EQ(workspace.divadd_long(0, 1, words, 1), 1);
  EXPECT_EQ(words[0], 11u);
  EXPECT_EQ(words[1], 0u);
  EXPECT_EQ(words[2], 0u);
}

TEST(MutableBigintArithmetic, PowerOfTwoInverses) {
  EXPECT_EQ(mutable_bigint::mod_inverse_bp2(mutable_bigint(11), 3).to_long(), 7u);
  EXPECT_EQ(mutable_bigint(3).mod_inverse_mp2(8).to_long(), 171u);
  EXPECT_EQ(mutable_bigint(3).mod_inverse_mp2(64).to_long(), UINT64_C(0xaaaaaaaaaaaaaaab));
  EXPECT_THROW(mutable_bigint(4).mod_inverse_mp2(8), std::runtime_error);
  const bigint modulus = bigint::ONE.shift_left(80);
  const bigint inverse = mutable_bigint(3).euclid_mod_inverse(80).to_bigint();
  EXPECT_EQ(inverse.multiply(bigint("3")).mod(modulus).to_string(), "1");
  EXPECT_EQ(mutable_bigint(3).mod_inverse_mp2(80).to_bigint().compare_to(inverse), 0);
}

TEST(MutableBigintArithmetic, CarryBorrowAndProducts) {
  mutable_bigint n(UINT32_MAX);
  n.add(mutable_bigint::ONE);
  EXPECT_EQ(n.to_long(), UINT64_C(1) << 32);
  EXPECT_EQ(n.subtract(mutable_bigint::ONE), 1);
  EXPECT_EQ(n.to_long(), UINT32_MAX);
  mutable_bigint product;
  n.mul(2, product);
  EXPECT_EQ(product.to_long(), UINT64_C(8589934590));
  n.multiply(mutable_bigint(UINT32_MAX), product);
  EXPECT_EQ(product.to_long(), UINT64_C(0xfffffffe00000001));
  EXPECT_EQ(product.sqrt().to_long(), UINT32_MAX);
}

TEST(MutableBigintArithmetic, ShiftedAndDisjointAddition) {
  mutable_bigint n(7);
  n.add_disjoint(mutable_bigint(3), 1);
  EXPECT_EQ(n.get_block(0, 2, 1).to_long(), 7u);
  EXPECT_EQ(n.get_block(1, 2, 1).to_long(), 3u);
  EXPECT_TRUE(n.get_block(2, 2, 1).is_zero());
  n.add_shifted(mutable_bigint(2), 1);
  EXPECT_EQ(n.to_long(), (UINT64_C(5) << 32) + 7);
  mutable_bigint lower(1);
  lower.add_lower(n, 1);
  EXPECT_EQ(lower.to_long(), 8u);
  EXPECT_EQ(n.get_lower_mutable(1).to_long(), 7u);
}

TEST(MutableBigintArithmetic, ShiftAndCompare) {
  mutable_bigint n(3);
  n.safe_left_shift(35);
  EXPECT_EQ(n.bit_length(), 37u);
  EXPECT_EQ(n.get_lowest_set_bit(), 35);
  EXPECT_TRUE(n.is_even());
  EXPECT_EQ(n.compare_shifted(mutable_bigint(24), 1), 0);
  n.safe_right_shift(35);
  EXPECT_TRUE(n.is_odd());
  EXPECT_EQ(n.compare_half(mutable_bigint(7)), -1);
  EXPECT_EQ(n.compare_half(mutable_bigint(6)), 0);
  n.safe_right_shift(64);
  EXPECT_TRUE(n.is_zero());
}

TEST(MutableBigintArithmetic, GcdAndModularInverse) {
  EXPECT_EQ(mutable_bigint::binary_gcd(48, 18), 6u);
  EXPECT_EQ(mutable_bigint(48).hybrid_gcd(mutable_bigint(18)).to_long(), 6u);
  EXPECT_EQ(mutable_bigint(7).mod_inverse(mutable_bigint(11)).to_long(), 8u);
  EXPECT_EQ(mutable_bigint(7).mutable_mod_inverse(mutable_bigint(40)).to_long(), 23u);
  EXPECT_THROW(mutable_bigint(6).mutable_mod_inverse(mutable_bigint(12)), std::runtime_error);
}

TEST(MutableBigintArithmetic, BurnikelGcdInverseAndShiftGaps) {
  EXPECT_EQ(mutable_bigint::div_word(5, 1), 5u);
  EXPECT_EQ(mutable_bigint::binary_gcd(0u, 0u), 0u);
  EXPECT_EQ(mutable_bigint::binary_gcd(5u, 0u), 5u);
  EXPECT_EQ(mutable_bigint::binary_gcd(0u, 5u), 5u);
  EXPECT_EQ(mutable_bigint::binary_gcd(15u, 9u), 3u);

  mutable_bigint quotient;
  EXPECT_THROW(mutable_bigint(5).divide(UINT64_C(0), quotient), std::runtime_error);
  EXPECT_EQ(mutable_bigint().divide(UINT64_C(3), quotient), 0u);
  mutable_bigint remainder;
  EXPECT_EQ(mutable_bigint().divide(UINT64_C(3), quotient, remainder), 0u);

  mutable_bigint numer;
  numer.ones(6);
  mutable_bigint denom;
  denom.ones(4);
  mutable_bigint q3;
  mutable_bigint rem3 = numer.divide3n2n(denom, q3);
  mutable_bigint numer_copy;
  numer_copy.ones(6);
  mutable_bigint denom_copy;
  denom_copy.ones(4);
  EXPECT_EQ(q3.to_bigint().multiply(denom_copy.to_bigint()).add(rem3.to_bigint()).compare_to(numer_copy.to_bigint()),
            0);

  mutable_bigint divisor(1);
  divisor.left_shift(32 * 79);
  mutable_bigint small(7);
  EXPECT_EQ(small.divide_and_remainder_burnikel_ziegler(divisor, quotient).to_bigint().to_string(), "7");
  EXPECT_TRUE(quotient.is_zero());

  mutable_bigint same_a(1);
  same_a.left_shift(32 * 79);
  mutable_bigint same_b(1);
  same_b.left_shift(32 * 79);
  mutable_bigint same_rem = same_a.divide_and_remainder_burnikel_ziegler(same_b, quotient);
  EXPECT_EQ(quotient.to_bigint().to_string(), "1");
  EXPECT_TRUE(same_rem.is_zero());

  mutable_bigint dividend(1);
  dividend.left_shift(32 * 160);
  mutable_bigint wide_rem = dividend.divide(divisor, quotient);
  mutable_bigint expected_quot(1);
  expected_quot.left_shift(32 * 81);
  EXPECT_EQ(quotient.to_bigint().compare_to(expected_quot.to_bigint()), 0);
  EXPECT_TRUE(wide_rem.is_zero());

  mutable_bigint knuth_numer(1);
  knuth_numer.left_shift(96);
  mutable_bigint knuth_sub(1);
  knuth_sub.left_shift(63);
  EXPECT_GT(knuth_numer.subtract(knuth_sub), 0);
  mutable_bigint knuth_div(1);
  knuth_div.left_shift(63);
  knuth_numer.divide_knuth(knuth_div, quotient);
  EXPECT_EQ(quotient.to_bigint().compare_to(
                bigint::ONE.shift_left(96).subtract(bigint::ONE.shift_left(63)).divide(bigint::ONE.shift_left(63))),
            0);

  mutable_bigint long_numer(1);
  long_numer.left_shift(96);
  mutable_bigint long_sub(1);
  long_sub.left_shift(64);
  EXPECT_GT(long_numer.subtract(long_sub), 0);
  const std::uint64_t long_rem = long_numer.divide(UINT64_C(0x80000000ffffffff), quotient);
  const auto long_expected =
      bigint::ONE.shift_left(96).subtract(bigint::ONE.shift_left(64)).divide_and_remainder(bigint("9223372041149743103"));
  EXPECT_EQ(quotient.to_bigint().compare_to(long_expected.first), 0);
  EXPECT_EQ(long_rem, long_expected.second.to_long());

  mutable_bigint zero;
  mutable_bigint fifteen(15);
  EXPECT_EQ(zero.binary_gcd(fifteen).to_bigint().to_string(), "15");
  EXPECT_EQ(fifteen.binary_gcd(zero).to_bigint().to_string(), "15");
  mutable_bigint g1(1);
  g1.left_shift(80);
  g1.add(mutable_bigint(9));
  mutable_bigint g2(1);
  g2.left_shift(40);
  g2.add(mutable_bigint(15));
  EXPECT_FALSE(g1.binary_gcd(g2).is_zero());

  mutable_bigint tall(1);
  tall.left_shift(96);
  tall.add(mutable_bigint(1));
  mutable_bigint short_b(1);
  short_b.left_shift(32);
  EXPECT_EQ(tall.hybrid_gcd(short_b).to_bigint().to_string(), "1");
  EXPECT_EQ(mutable_bigint().hybrid_gcd(mutable_bigint(30)).to_bigint().to_string(), "30");

  mutable_bigint odd_wide(1);
  odd_wide.left_shift(32);
  odd_wide.add(mutable_bigint(1));
  const bigint mod40 = bigint::ONE.shift_left(40);
  EXPECT_EQ(odd_wide.mod_inverse_mp2(40).to_bigint().multiply(odd_wide.to_bigint()).mod(mod40).to_string(), "1");
  const bigint mod80 = bigint::ONE.shift_left(80);
  EXPECT_EQ(mutable_bigint(3).euclid_mod_inverse(80).to_bigint().multiply(bigint("3")).mod(mod80).to_string(), "1");
  EXPECT_THROW(mutable_bigint(2).euclid_mod_inverse(8), std::runtime_error);

  mutable_bigint longer(1);
  longer.left_shift(64);
  longer.add_shifted(mutable_bigint(1), 0);
  EXPECT_EQ(longer.to_bigint().to_string(), "18446744073709551617");

  mutable_bigint room(UINT32_MAX);
  room.ensure_capacity(4);
  room.offset_ = room.value_.length() - 1;
  room.int_len_ = 1;
  room.value_[room.offset_] = UINT32_MAX;
  room.add_shifted(mutable_bigint(1), 0);
  EXPECT_EQ(room.to_bigint().to_string(), "4294967296");

  mutable_bigint tiny(1);
  mutable_bigint huge(1);
  huge.left_shift(64);
  EXPECT_LT(tiny.subtract(huge), 0);
  EXPECT_EQ(tiny.to_bigint().to_string(), "18446744073709551615");

  mutable_bigint narrow(1);
  narrow.copy_value(huge);
  EXPECT_EQ(narrow.to_bigint().compare_to(huge.to_bigint()), 0);

  mutable_bigint shifted_room(1);
  shifted_room.ensure_capacity(6);
  shifted_room.offset_ = 2;
  shifted_room.int_len_ = 1;
  shifted_room.value_[2] = 1;
  shifted_room.left_shift(40);
  EXPECT_GT(shifted_room.bit_length(), 40u);

  mutable_bigint pow(1);
  pow.left_shift(64);
  mutable_bigint one(1);
  EXPECT_EQ(pow.difference(one), 1);
  EXPECT_EQ(pow.to_bigint().to_string(), "18446744073709551615");

  mutable_bigint hi(1);
  hi.left_shift(64);
  EXPECT_EQ(hi.compare_shifted(one, 0), 1);
  EXPECT_EQ(mutable_bigint(5).compare_shifted(mutable_bigint(9), 0), -1);
  EXPECT_EQ(mutable_bigint(9).compare_shifted(mutable_bigint(5), 0), 1);
  EXPECT_EQ(mutable_bigint().compare_half(mutable_bigint(5)), -1);
  EXPECT_EQ(hi.compare_half(one), 1);

  EXPECT_EQ(mutable_bigint().to_long(), 0u);
  mutable_bigint fake_zero(1);
  fake_zero.value_[fake_zero.offset_] = 0;
  fake_zero.int_len_ = 1;
  EXPECT_EQ(fake_zero.get_lowest_set_bit(), -1);
}

TEST(MutableBigintArithmetic, NormalizedZeroAndGcd) {
  // uint32 ctor builds a canonical zero; denormal zeros are normalized at gcd entry.
  EXPECT_TRUE(mutable_bigint(0).is_zero());
  EXPECT_EQ(mutable_bigint(0).int_len_, 0);
  EXPECT_EQ(mutable_bigint(0).hybrid_gcd(mutable_bigint(18)).to_long(), 18u);
  EXPECT_EQ(mutable_bigint(18).hybrid_gcd(mutable_bigint(0)).to_long(), 18u);
  EXPECT_TRUE(mutable_bigint(0).hybrid_gcd(mutable_bigint(0)).is_zero());

  mutable_bigint denorm;
  denorm.set_value(jarray<std::uint32_t>{0}, 1);  // fake zero: int_len==1, limb 0
  EXPECT_FALSE(denorm.is_zero());
  EXPECT_EQ(denorm.hybrid_gcd(mutable_bigint(18)).to_long(), 18u);
  mutable_bigint other(18);
  EXPECT_EQ(other.hybrid_gcd(denorm).to_long(), 18u);
  mutable_bigint a(48), b(18);
  EXPECT_EQ(a.binary_gcd(b).to_long(), 6u);
}

TEST(MutableBigintArithmetic, SaturatedQuotientAndAddBack) {
  mutable_bigint numer(1);
  numer.left_shift(95);
  mutable_bigint denom(1);
  denom.left_shift(63);
  denom.add(mutable_bigint(1));
  const bigint expected_n = bigint::ONE.shift_left(95);
  const bigint expected_d = bigint::ONE.shift_left(63).add(bigint::ONE);
  const auto expected = expected_n.divide_and_remainder(expected_d);

  mutable_bigint quotient;
  mutable_bigint remainder = numer.divide_knuth(denom, quotient);
  EXPECT_EQ(quotient.to_bigint().compare_to(expected.first), 0);
  EXPECT_EQ(remainder.to_bigint().compare_to(expected.second), 0);

  mutable_bigint long_quot;
  const std::uint64_t long_rem = numer.divide(UINT64_C(0x8000000000000001), long_quot);
  EXPECT_EQ(long_quot.to_bigint().compare_to(expected.first), 0);
  EXPECT_EQ(long_rem, expected.second.to_long());

  mutable_bigint empty_quot;
  empty_quot.value_ = jarray<std::uint32_t>();
  EXPECT_EQ(mutable_bigint(10).divide_one_word(3, empty_quot), 1u);
  EXPECT_EQ(empty_quot.to_long(), 3u);
  empty_quot.value_ = jarray<std::uint32_t>();
  mutable_bigint five(5);
  five.divide_knuth(five, empty_quot);
  EXPECT_EQ(empty_quot.to_long(), 1u);

  const bigint block = bigint::ONE.shift_left(32).add(bigint("3"));
  const bigint near = bigint::ONE.shift_left(32).subtract(bigint("2"));
  mutable_bigint dividend = near.multiply(block).to_mutable();
  mutable_bigint divisor = block.to_mutable();
  mutable_bigint q3;
  mutable_bigint r3 = dividend.divide3n2n(divisor, q3);
  EXPECT_EQ(q3.to_bigint().compare_to(near), 0);
  EXPECT_TRUE(r3.is_zero());

  mutable_bigint low(1);
  low.left_shift(32 * 79);
  mutable_bigint high(2);
  high.left_shift(32 * 79);
  mutable_bigint q_short;
  mutable_bigint r_short = low.divide_and_remainder_burnikel_ziegler(high, q_short);
  EXPECT_TRUE(q_short.is_zero());
  EXPECT_EQ(r_short.to_bigint().compare_to(low.to_bigint()), 0);
}

TEST(MutableBigintArithmetic, LongDivQhatAndCopyShift) {
  // Long magnitude: nh==dh saturation + divadd_long restore.
  const bigint d = bigint::ONE.shift_left(63).add(bigint("3"));
  const bigint n = bigint::ONE.shift_left(95).add(bigint::ONE.shift_left(64).subtract(bigint::ONE));
  mutable_bigint q;
  mutable_bigint rem;
  const std::uint64_t r = mutable_bigint(n).divide(d.to_long(), q, rem);
  const auto expected = n.divide_and_remainder(d);
  EXPECT_EQ(q.to_bigint().compare_to(expected.first), 0);
  EXPECT_EQ(r, expected.second.to_long());

  // copy_and_shift path: divisor needs left normalization shift.
  mutable_bigint a(1);
  a.left_shift(90);
  a.add(mutable_bigint(0xffffffffu));
  mutable_bigint b(1);
  b.left_shift(40);
  b.add(mutable_bigint(3));
  mutable_bigint qq;
  mutable_bigint rr = a.divide_knuth(b, qq);
  EXPECT_EQ(qq.to_bigint().multiply(b.to_bigint()).add(rr.to_bigint()).compare_to(a.to_bigint()), 0);

  // need_remainder=false still fills quotient; remainder object is unused/empty.
  mutable_bigint q2;
  mutable_bigint unused = a.divide(b, q2, false);
  EXPECT_TRUE(unused.is_zero());
  EXPECT_EQ(q2.to_bigint().compare_to(qq.to_bigint()), 0);

  // get_block last-block truncation and out-of-range zero.
  EXPECT_TRUE(a.get_block(50, 51, 2).is_zero());
  EXPECT_FALSE(a.get_block(0, 2, a.int_len_).is_zero());
}

TEST(MutableBigintArithmetic, EqualLimbGcdAndEuclidEarlyExit) {
  mutable_bigint shared(1);
  shared.left_shift(32);
  shared.add(mutable_bigint(1));
  shared.left_shift(4);
  mutable_bigint same(shared);
  EXPECT_EQ(shared.binary_gcd(same).to_bigint().compare_to(shared.to_bigint()), 0);

  EXPECT_EQ(mutable_bigint(3).euclid_mod_inverse(7).to_bigint().to_string(), "43");
  EXPECT_EQ(mutable_bigint(7).euclid_mod_inverse(8).to_bigint().to_string(), "183");
  EXPECT_THROW(mutable_bigint(6).euclid_mod_inverse(3), std::runtime_error);
  EXPECT_THROW(mutable_bigint(12).euclid_mod_inverse(5), std::runtime_error);

  mutable_bigint wide(1);
  wide.left_shift(64);
  wide.subtract(mutable_bigint(1));
  const bigint mod80 = bigint::ONE.shift_left(80);
  EXPECT_EQ(wide.euclid_mod_inverse(80).to_bigint().multiply(wide.to_bigint()).mod(mod80).to_string(), "1");

  EXPECT_EQ(mutable_bigint::fixup(mutable_bigint(1), mutable_bigint(7), 40).to_bigint().to_string(), "4");
  EXPECT_EQ(mutable_bigint::fixup(mutable_bigint(20), mutable_bigint(7), 0).to_bigint().to_string(), "6");
}

TEST(MutableBigintArithmetic, CoverageHolesBatch) {
  // is_normal false when active range exceeds storage.
  mutable_bigint weird(1);
  weird.offset_ = 5;
  weird.int_len_ = 5;
  EXPECT_FALSE(weird.is_normal());

  EXPECT_TRUE(mutable_bigint().sqrt().is_zero());
  EXPECT_EQ(mutable_bigint(1).sqrt().to_long(), 1u);
  EXPECT_EQ(mutable_bigint(2).sqrt().to_long(), 1u);
  EXPECT_EQ(mutable_bigint(3).sqrt().to_long(), 1u);

  // binary_gcd equal multi-limb values with shared trailing zeros (k > 0, difference==0 break).
  mutable_bigint g1(3);
  g1.left_shift(40);
  mutable_bigint g2(3);
  g2.left_shift(40);
  EXPECT_EQ(g1.binary_gcd(g2).to_bigint().compare_to(bigint("3").shift_left(40)), 0);

  // Even gcd with trailing zeros where loop exits via multi-limb equality after shifts.
  mutable_bigint e1(15);
  e1.left_shift(33);
  mutable_bigint e2(25);
  e2.left_shift(33);
  EXPECT_EQ(e1.binary_gcd(e2).to_bigint().compare_to(bigint("5").shift_left(33)), 0);

  // fixup / mod_inverse_mp2 with k spanning whole words (k>>5 loop) and c>=p reduction.
  mutable_bigint odd(1);
  odd.left_shift(32);
  odd.add(mutable_bigint(1));  // 2^32+1
  const bigint mod96 = bigint::ONE.shift_left(96);
  EXPECT_EQ(odd.mod_inverse_mp2(96).to_bigint().multiply(odd.to_bigint()).mod(mod96).to_string(), "1");

  // euclid_mod_inverse early return when a becomes one; not invertible throws.
  EXPECT_EQ(mutable_bigint(5).euclid_mod_inverse(6).to_bigint().multiply(bigint("5")).mod(bigint::ONE.shift_left(6)).to_string(), "1");
  EXPECT_THROW(mutable_bigint(6).euclid_mod_inverse(4), std::runtime_error);
  // Odd bases are always invertible mod 2^k; even bases throw earlier.

  // add_shifted zero early-out; non-zero with carry into high words (x>0 remaining + carry).
  mutable_bigint base(1);
  base.left_shift(64);
  base.add_shifted(mutable_bigint(), 1);
  EXPECT_EQ(base.to_bigint().compare_to(bigint::ONE.shift_left(64)), 0);
  mutable_bigint wide(UINT32_MAX);
  wide.left_shift(32);
  wide.add(mutable_bigint(UINT32_MAX));
  wide.add_shifted(mutable_bigint(1), 0);  // carry through low
  EXPECT_EQ(wide.to_bigint().to_string(), "18446744073709551616");

  // mul(y=0) clears destination.
  mutable_bigint dest(99);
  mutable_bigint(5).mul(0, dest);
  EXPECT_TRUE(dest.is_zero());
  mutable_bigint(5).mul(1, dest);
  EXPECT_EQ(dest.to_long(), 5u);
}
