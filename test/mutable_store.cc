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
  EXPECT_TRUE(copy.is_zero());
  EXPECT_TRUE(moved.is_one());
  source = std::move(moved);
  EXPECT_TRUE(moved.is_zero());
  EXPECT_EQ(source.get_magnitude_array().length(), 1);
  source.reset();
  EXPECT_TRUE(source.is_zero());
  EXPECT_TRUE(source.is_normal());
}
