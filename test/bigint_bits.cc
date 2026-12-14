#include <gtest/gtest.h>

#include <decimal/decimal.h>

#include <cstdint>

namespace {

TEST(BigintBit, ShiftOperations) {
  EXPECT_EQ(bigint("1").shift_left(65).to_string(), "36893488147419103232");
  EXPECT_EQ(bigint("36893488147419103232").shift_right(65).to_string(), "1");
  EXPECT_EQ(bigint("-9").shift_right(1).to_string(), "-5");
  EXPECT_EQ(bigint("3").shift_left(-1).to_string(), "1");
  EXPECT_EQ(bigint("3").shift_right(-2).to_string(), "12");
  EXPECT_EQ(bigint("4294967296").shift_right_impl(-1).signum(), 0);
  EXPECT_EQ(bigint::ONE.shift_left(INT32_MIN).signum(), 0);
  EXPECT_EQ(bigint("-5").shift_left(INT32_MIN).to_int(), -1);
}

TEST(BigintBit, LogicalOperations) {
  EXPECT_EQ(bigint("12").and_op(bigint("10")).to_string(), "8");
  EXPECT_EQ(bigint("12").or_op(bigint("10")).to_string(), "14");
  EXPECT_EQ(bigint("12").xor_op(bigint("10")).to_string(), "6");
  EXPECT_EQ(bigint("12").not_op().to_string(), "-13");
  EXPECT_EQ(bigint("15").and_not(bigint("10")).to_string(), "5");
  EXPECT_EQ(bigint("-1").and_op(bigint("123456789")).to_string(), "123456789");
  EXPECT_EQ(bigint("-1").xor_op(bigint("123456789")).to_string(), "-123456790");
}

TEST(BigintBit, IndividualBits) {
  const bigint value("40");
  EXPECT_TRUE(value.test_bit(3));
  EXPECT_TRUE(value.test_bit(5));
  EXPECT_FALSE(value.test_bit(4));
  EXPECT_EQ(value.set_bit(4).to_string(), "56");
  EXPECT_EQ(value.clear_bit(3).to_string(), "32");
  EXPECT_EQ(value.flip_bit(5).to_string(), "8");
  EXPECT_EQ(value.get_lowest_set_bit(), 3);
  EXPECT_EQ(value.bit_length(), 6);
  EXPECT_EQ(value.bit_count(), 2);
  EXPECT_EQ(bigint::ZERO.get_lowest_set_bit(), -1);
  EXPECT_TRUE(bigint("-8").test_bit(100));
  EXPECT_EQ(bigint("-8").bit_length(), 3);
  EXPECT_THROW(value.test_bit(-1), std::runtime_error);
  EXPECT_THROW(value.set_bit(-1), std::runtime_error);
}

TEST(BigintBit, LimbShiftsAndBorrow) {
  auto words = bigint::left_shift(jarray<std::uint32_t>{0x80000001u}, 1, 1);
  ASSERT_EQ(words.length(), 2);
  EXPECT_EQ(words[0], 1u);
  EXPECT_EQ(words[1], 2u);
  bigint::primitive_right_shift(words, 2, 1);
  EXPECT_EQ(words[0], 0u);
  EXPECT_EQ(words[1], 0x80000001u);
  EXPECT_EQ(bigint::sub_n(words, jarray<std::uint32_t>{1, 2}, 2), -1);
  EXPECT_EQ(words[0], UINT32_MAX);
  EXPECT_EQ(words[1], 0x7fffffffu);
}

TEST(BigintBit, ExtraShiftAndBitCountEdges) {
  EXPECT_EQ(bigint::ZERO.shift_left(100).to_string(), "0");
  EXPECT_EQ(bigint::ZERO.shift_right(100).to_string(), "0");
  EXPECT_EQ(bigint("-1").shift_left(0).to_string(), "-1");
  EXPECT_EQ(bigint("-1").bit_count(), 0);
  EXPECT_EQ(bigint("0").bit_count(), 0);
  EXPECT_EQ(bigint("-1").get_lowest_set_bit(), 0);
  EXPECT_EQ(bigint::ONE.shift_left(200).get_lowest_set_bit(), 200);
  EXPECT_EQ(bigint("-9").clear_bit(0).to_string(), "-10");
  EXPECT_EQ(bigint("-9").set_bit(1).to_string(), "-9");
  EXPECT_EQ(bigint("-9").flip_bit(3).to_string(), "-1");
  EXPECT_THROW(bigint("1").clear_bit(-1), std::runtime_error);
  EXPECT_THROW(bigint("1").flip_bit(-1), std::runtime_error);
  EXPECT_TRUE(bigint("-1").test_bit(0));
  EXPECT_TRUE(bigint("-1").test_bit(1000));
}

TEST(BigintBit, ArithmeticShiftPastEndAndOnesLost) {
  EXPECT_EQ(bigint("5").shift_right(64).to_string(), "0");
  EXPECT_EQ(bigint("-5").shift_right(64).to_string(), "-1");
  EXPECT_EQ(bigint("-5").shift_right(96).to_string(), "-1");
  EXPECT_EQ(bigint("4294967296").shift_right(32).to_string(), "1");
  EXPECT_EQ(bigint("-4294967296").shift_right(32).to_string(), "-1");
  EXPECT_EQ(bigint("-4294967297").shift_right(32).to_string(), "-2");
  EXPECT_EQ(bigint("3").shift_left(0).to_string(), "3");
  EXPECT_EQ(bigint("-3").shift_right(0).to_string(), "-3");
  EXPECT_EQ(bigint::ONE.shift_left(31).negate().shift_right(1).to_string(), "-1073741824");
}

}  // namespace
