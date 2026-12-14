#include <decimal/decimal.h>
#include <gtest/gtest.h>

#include <cstdint>
#include <utility>

TEST(SignedMutableBigint, CopyAndMovePreserveSign) {
  signed_mutable_bigint source(mutable_bigint(42));
  source.set_sign(-1);
  signed_mutable_bigint copy(source);
  signed_mutable_bigint assigned;
  assigned = copy;
  signed_mutable_bigint moved(std::move(copy));
  EXPECT_EQ(moved.sign(), -1);
  EXPECT_EQ(moved.to_long(), 42u);
  EXPECT_TRUE(copy.is_zero());  // NOLINT(bugprone-use-after-move)
  EXPECT_EQ(copy.sign(), 1);
  copy = std::move(assigned);
  EXPECT_EQ(copy.sign(), -1);
  EXPECT_EQ(copy.to_long(), 42u);
  EXPECT_TRUE(assigned.is_zero());  // NOLINT(bugprone-use-after-move)
  EXPECT_EQ(assigned.sign(), 1);
}

TEST(SignedMutableBigint, AddAndSubtractBothOperandTypes) {
  signed_mutable_bigint n(3);
  signed_mutable_bigint negative(8);
  negative.set_sign(-1);
  n.signed_add(negative);
  EXPECT_EQ(n.sign(), -1);
  EXPECT_EQ(n.to_long(), 5u);
  n.signed_subtract(negative);
  EXPECT_EQ(n.sign(), 1);
  EXPECT_EQ(n.to_long(), 3u);
  n.signed_subtract(mutable_bigint(7));
  EXPECT_EQ(n.sign(), -1);
  EXPECT_EQ(n.to_long(), 4u);
  n.signed_add(mutable_bigint(9));
  EXPECT_EQ(n.sign(), 1);
  EXPECT_EQ(n.to_long(), 5u);
  n.signed_subtract(mutable_bigint(5));
  EXPECT_TRUE(n.is_zero());
  EXPECT_EQ(n.sign(), 1);
}

TEST(SignedMutableBigint, SelfAssignAndSameSign) {
  signed_mutable_bigint value(6);
  value = value;
  EXPECT_EQ(value.to_long(), 6u);
  EXPECT_EQ(value.sign(), 1);
  value = std::move(value);
  EXPECT_EQ(value.to_long(), 6u);

  signed_mutable_bigint positive(3);
  signed_mutable_bigint also_positive(4);
  positive.signed_add(also_positive);
  EXPECT_EQ(positive.sign(), 1);
  EXPECT_EQ(positive.to_long(), 7u);
  positive.set_sign(-1);
  also_positive.set_sign(-1);
  positive.signed_add(also_positive);
  EXPECT_EQ(positive.sign(), -1);
  EXPECT_EQ(positive.to_long(), 11u);

  signed_mutable_bigint mixed(3);
  signed_mutable_bigint negative(4);
  negative.set_sign(-1);
  mixed.signed_subtract(negative);
  EXPECT_EQ(mixed.sign(), 1);
  EXPECT_EQ(mixed.to_long(), 7u);

  signed_mutable_bigint negative_base(3);
  negative_base.set_sign(-1);
  negative_base.signed_subtract(mutable_bigint(4));
  EXPECT_EQ(negative_base.sign(), -1);
  EXPECT_EQ(negative_base.to_long(), 7u);
  negative_base.signed_add(mutable_bigint(7));
  EXPECT_TRUE(negative_base.is_zero());
  // Java SignedMutableBigInteger: signedAdd may leave sign==0; only signedSubtract(Mutable)
  // forces sign back to 1 when intLen==0. Keep that contract.
  EXPECT_EQ(negative_base.sign(), 0);
}

TEST(SignedMutableBigint, SelfAssignAndMoreSignCombos) {
  signed_mutable_bigint a(11);
  a = a;
  EXPECT_EQ(a.to_long(), 11u);
  signed_mutable_bigint b(std::move(a));
  b = b;
  EXPECT_EQ(b.to_long(), 11u);
  b.set_sign(-1);
  signed_mutable_bigint c(b);
  c.signed_add(b);
  EXPECT_EQ(c.sign(), -1);
  EXPECT_EQ(c.to_long(), 22u);
  c.signed_subtract(b);
  EXPECT_EQ(c.sign(), -1);
  EXPECT_EQ(c.to_long(), 11u);
  c.signed_add(mutable_bigint(11));
  EXPECT_TRUE(c.is_zero());
}

TEST(SignedMutableBigint, PositiveMagnitudeAdd) {
  signed_mutable_bigint positive(2);
  positive.signed_add(mutable_bigint(5));
  EXPECT_EQ(positive.sign(), 1);
  EXPECT_EQ(positive.to_long(), 7u);
  positive.signed_subtract(positive);
  EXPECT_TRUE(positive.is_zero());
}

TEST(SignedMutableBigint, CoverageHoles) {
  signed_mutable_bigint z;
  z.set_sign(0);
  EXPECT_EQ(z.sign(), 0);
  z.set_sign(1);
  EXPECT_EQ(z.sign(), 1);
  // Drive mutable_mod_inverse path where intermediate c >= p before fixup.
  mutable_bigint a(7);
  mutable_bigint m(1);
  m.left_shift(40);
  m.add(mutable_bigint(9));  // odd modulus
  EXPECT_EQ(a.mutable_mod_inverse(m).to_bigint().multiply(bigint("7")).mod(m.to_bigint()).to_string(), "1");
  EXPECT_EQ(mutable_bigint(3).mutable_mod_inverse(mutable_bigint(11)).to_long(), 4u);
  EXPECT_EQ(mutable_bigint(9).mutable_mod_inverse(mutable_bigint(13)).to_long(), 3u);
}

TEST(SignedMutableBigint, InverseReductionPath) {
  // Pairs where Schroeppel almost-inverse leaves |c| >= p before reduction.
  for (const auto [a_val, p_val] : {std::pair<std::uint32_t, std::uint32_t>{13, 15},
                                    {27, 29},
                                    {15, 37},
                                    {30, 37},
                                    {111, 113},
                                    {133, 135}}) {
    mutable_bigint a(a_val);
    mutable_bigint p(p_val);
    mutable_bigint inv = a.mutable_mod_inverse(p);
    EXPECT_EQ(inv.to_bigint()
                  .multiply(bigint(static_cast<std::int64_t>(a_val)))
                  .mod(bigint(static_cast<std::int64_t>(p_val)))
                  .to_string(),
              "1");
  }
  // Larger odd modulus that also reduces c before fixup.
  EXPECT_EQ(mutable_bigint(442017227u)
                .mutable_mod_inverse(mutable_bigint(1850157849u))
                .to_bigint()
                .multiply(bigint("442017227"))
                .mod(bigint("1850157849"))
                .to_string(),
            "1");
}
