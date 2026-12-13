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
