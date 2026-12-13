#include <decimal/decimal.h>
#include <gtest/gtest.h>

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
  EXPECT_TRUE(copy.is_zero());
  EXPECT_EQ(copy.sign(), 1);
  copy = std::move(assigned);
  EXPECT_EQ(copy.sign(), -1);
  EXPECT_EQ(copy.to_long(), 42u);
  EXPECT_TRUE(assigned.is_zero());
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
