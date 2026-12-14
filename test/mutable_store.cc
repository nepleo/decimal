#include <decimal/decimal.h>
#include <gtest/gtest.h>

#include <utility>

TEST(MutableBigintStorage, NormalizeAndCopyActiveWords) {
  const jarray<std::uint32_t> words{0, 2, UINT32_MAX};
  mutable_bigint value;
  value.set_value(words, 3);
  EXPECT_FALSE(value.is_normal());
  value.normalize();
  EXPECT_TRUE(value.is_normal());
  EXPECT_EQ(value.get_int(0), 2u);
  EXPECT_EQ(value.get_long(1), UINT64_C(4294967295));
  mutable_bigint copy;
  copy = value;
  value.set_int(0, 7);
  EXPECT_EQ(copy.get_int(0), 2u);
  EXPECT_EQ(copy.offset_, 0);
  EXPECT_EQ(copy.get_lower(1).to_string(), "4294967295");
  copy.copy_value(words);
  EXPECT_EQ(copy.to_bigint().to_string(), "12884901887");
  copy.copy_value(value);
  EXPECT_EQ(copy.to_long(), UINT64_C(34359738367));
  copy.set_value(jarray<std::uint32_t>{3, 4}, 1);
  EXPECT_EQ(copy.to_long(), 3u);
}

TEST(MutableBigintStorage, CapacityAndConversions) {
  mutable_bigint n(42);
  EXPECT_EQ(n.to_bigint(-1).to_string(), "-42");
  EXPECT_EQ(n.to_compact_value(-1), -42);
  EXPECT_EQ(n.to_decimal(-1, 2).to_plain_string(), "-0.42");
  n.ensure_capacity(3);
  n.set_int(2, 5);
  n.normalize();
  EXPECT_EQ(n.to_string(), "5");
  n.ones(2);
  EXPECT_EQ(n.to_long(), UINT64_MAX);
  EXPECT_EQ(n.to_decimal(1, 1).to_plain_string(), "1844674407370955161.5");
  n.keep_lower(1);
  EXPECT_EQ(n.to_long(), UINT32_MAX);
  n.clear();
  EXPECT_TRUE(n.is_zero());
}

TEST(MutableBigintStorage, CopyAndMoveAreIndependent) {
  mutable_bigint source(jarray<std::uint32_t>{0, 1});
  source.normalize();
  mutable_bigint copy(source);
  source.set_int(0, 2);
  EXPECT_TRUE(copy.is_one());
  mutable_bigint moved(std::move(copy));
  EXPECT_TRUE(copy.is_zero());  // NOLINT(bugprone-use-after-move)
  EXPECT_TRUE(moved.is_one());
  source = std::move(moved);
  EXPECT_TRUE(moved.is_zero());  // NOLINT(bugprone-use-after-move)
  EXPECT_EQ(source.get_magnitude_array().length(), 1);
  source.reset();
  EXPECT_TRUE(source.is_zero());
  EXPECT_TRUE(source.is_normal());
}

TEST(MutableBigintStorage, SelfAssignLowerZerosAndBlocks) {
  mutable_bigint value(9);
  value = value;
  EXPECT_EQ(value.to_long(), 9u);
  value = std::move(value);
  EXPECT_EQ(value.to_long(), 9u);

  EXPECT_TRUE(mutable_bigint().get_lower(2).is_zero());
  EXPECT_EQ(mutable_bigint(5).get_lower(4).to_string(), "5");
  mutable_bigint shifted(1);
  shifted.left_shift(64);
  EXPECT_TRUE(shifted.get_lower(2).is_zero());
  EXPECT_TRUE(shifted.get_lower_mutable(2).is_zero());
  EXPECT_EQ(mutable_bigint(5).get_lower_mutable(4).to_long(), 5u);
  EXPECT_TRUE(mutable_bigint().get_lower_mutable(3).is_zero());
  EXPECT_EQ(shifted.bit_length(), 65u);
  EXPECT_EQ(mutable_bigint().bit_length(), 0u);
  EXPECT_EQ(mutable_bigint().get_lowest_set_bit(), -1);

  EXPECT_TRUE(mutable_bigint(5).to_bigint(0).is_zero());
  EXPECT_TRUE(mutable_bigint().to_bigint(1).is_zero());
  EXPECT_EQ(mutable_bigint(5).to_compact_value(0), 0);
  EXPECT_EQ(mutable_bigint().to_decimal(1, 0).to_plain_string(), "0");

  mutable_bigint wide(UINT32_MAX);
  wide.left_shift(8);
  wide.right_shift(4);
  wide.left_shift(70);
  EXPECT_GT(wide.bit_length(), 70u);
  (void)wide.get_magnitude_array();
  wide.ones(1);
  wide.ones(4);
  EXPECT_EQ(wide.int_len_, 4);
  wide.keep_lower(10);
  EXPECT_EQ(wide.int_len_, 4);

  mutable_bigint block(1);
  block.left_shift(32 * 6);
  EXPECT_TRUE(block.get_block(2, 4, 3).is_zero());
  EXPECT_FALSE(block.get_block(0, 3, 2).is_zero());
  EXPECT_TRUE(block.get_block(8, 10, 2).is_zero());
}

TEST(MutableBigintStorage, SelfAssignAndExpandingAdd) {
  mutable_bigint a(9);
  a = a;
  EXPECT_EQ(a.to_long(), 9u);
  mutable_bigint b(std::move(a));
  b = std::move(b);
  EXPECT_EQ(b.to_long(), 9u);

  // Force add carry that grows the result buffer.
  mutable_bigint n;
  n.ones(2);
  n.add(mutable_bigint::ONE);
  EXPECT_EQ(n.to_string(), "18446744073709551616");
  n.subtract(mutable_bigint::ONE);
  EXPECT_EQ(n.to_long(), UINT64_MAX);

  mutable_bigint wide(jarray<std::uint32_t>{1, 0, 0});
  wide.normalize();
  wide.add_shifted(mutable_bigint(UINT32_MAX), 2);
  EXPECT_GT(wide.bit_length(), 64u);
}
