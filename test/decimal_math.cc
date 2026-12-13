#include <gtest/gtest.h>

#include <decimal/decimal.h>

#include <array>
#include <cstdint>

namespace {

TEST(DecimalArithmetic, AddSubtractMultiply) {
  EXPECT_EQ(decimal("1.20").add(decimal("3.4")).to_string(), "4.60");
  EXPECT_EQ(decimal("1.20").subtract(decimal("3.4")).to_string(), "-2.20");
  EXPECT_EQ(decimal("-12.5").multiply(decimal("0.08")).to_string(), "-1.000");
  EXPECT_EQ(decimal("999999999999999999").add(decimal("1")).to_string(), "1000000000000000000");
  EXPECT_EQ(decimal("9223372036854775807").add(decimal("1")).to_string(), "9223372036854775808");
  EXPECT_EQ(decimal("9223372036854775807").multiply(decimal("2")).to_string(), "18446744073709551614");
  EXPECT_EQ(decimal("10000000000000000000").subtract(decimal("9999999999999999999")).to_string(), "1");

  const math_context mc(3, round_mode::HALF_UP);
  EXPECT_EQ(decimal("1.2345").add(decimal("9.8765"), mc).to_string(), "11.1");
  EXPECT_EQ(decimal("9.8765").subtract(decimal("1.2345"), mc).to_string(), "8.64");
  EXPECT_EQ(decimal("12.34").multiply(decimal("5.678"), mc).to_string(), "70.1");
  EXPECT_EQ(decimal("1E+100").add(decimal("1"), math_context(5, round_mode::HALF_EVEN)).to_string(), "1.0000E+100");
}

TEST(DecimalArithmetic, RepresentationCombinations) {
  const bigint huge("123456789012345678901234567890");
  EXPECT_EQ(decimal::add_compact(12, 30, 1).to_string(), "4.2");
  EXPECT_EQ(decimal::add_compact_unaligned(12, 1, 34, 2).to_string(), "1.54");
  EXPECT_EQ(decimal::add_mixed(12, 1, huge, 2).to_string(), "1234567890123456789012345680.10");
  EXPECT_EQ(decimal::add_inflated(huge, 2, bigint("10"), 1).to_string(), "1234567890123456789012345679.90");
  EXPECT_EQ(decimal::multiply_compact(125, 8, 3).to_string(), "1.000");
  EXPECT_EQ(decimal::multiply_mixed(2, huge, 2).to_string(), "2469135780246913578024691357.80");
  EXPECT_EQ(decimal::multiply_inflated(huge, bigint("3"), 1).to_string(), "37037036703703703670370370367.0");
}

TEST(DecimalArithmetic, ComparisonAndUnaryOperations) {
  EXPECT_EQ(decimal("2.0").compare_to(decimal("2.00")), 0);
  EXPECT_FALSE(decimal("2.0").equals(decimal("2.00")));
  EXPECT_TRUE(decimal("2.00").equals(decimal("2.00")));
  EXPECT_EQ(decimal("-3").min(decimal("2")).to_string(), "-3");
  EXPECT_EQ(decimal("-3").max(decimal("2")).to_string(), "2");
  EXPECT_EQ(decimal("-12.30").abs().to_string(), "12.30");
  EXPECT_EQ(decimal("12.30").negate().to_string(), "-12.30");
  EXPECT_EQ(decimal("1.2345").plus(math_context(3, round_mode::HALF_EVEN)).to_string(), "1.23");
  EXPECT_EQ(decimal("-1.2355").abs(math_context(4, round_mode::HALF_EVEN)).to_string(), "1.236");
  EXPECT_TRUE(decimal("0.000").is_zero());
  EXPECT_FALSE(decimal("0.001").is_zero());
  EXPECT_EQ(decimal("2.0").hash_code(), decimal::value_of(20, 1).hash_code());
  EXPECT_NE(decimal("2.0").hash_code(), decimal("2.00").hash_code());
}

TEST(DecimalArithmetic, ArithmeticProperties) {
  const std::array<const char*, 7> values = {"0", "1.25", "-7.5", "99999999999999999999", "1E-20",
                                              "-123456789.0001", "3.1415926535897932384626"};
  for (const char* lhs_text : values) {
    const decimal lhs(lhs_text);
    EXPECT_TRUE(lhs.add(decimal::ZERO).equals(lhs));
    EXPECT_TRUE(lhs.multiply(decimal::ONE).equals(lhs));
    for (const char* rhs_text : values) {
      const decimal rhs(rhs_text);
      EXPECT_EQ(lhs.add(rhs).compare_to(rhs.add(lhs)), 0);
      EXPECT_EQ(lhs.multiply(rhs).compare_to(rhs.multiply(lhs)), 0);
      EXPECT_EQ(lhs.subtract(rhs).add(rhs).compare_to(lhs), 0);
    }
  }
}

TEST(DecimalArithmetic, UnaryPlusAndRoundedSquare) {
  EXPECT_TRUE(decimal("-2.50").plus().equals(decimal("-2.50")));
  EXPECT_EQ(decimal::square(decimal("-1.25"), math_context(3)).to_string(), "1.56");
  const bigint x("10000000000000000000");
  const bigint y("30000000000000000000");
  EXPECT_EQ(decimal::multiply_and_round(x, y, 36, math_context(3)).to_plain_string(), "300");
  EXPECT_EQ(decimal::compare_magnitude_normalized(x, 2, x.multiply(10), 3), 0);
}

}  // namespace
