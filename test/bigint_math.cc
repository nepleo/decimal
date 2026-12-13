#include <gtest/gtest.h>

#include <decimal/decimal.h>

#include <array>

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

}  // namespace
