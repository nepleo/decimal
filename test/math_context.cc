#include <decimal/decimal.h>
#include <gtest/gtest.h>

#include <utility>

TEST(MathContext, PrecisionAndRounding) {
  EXPECT_THROW(math_context(-1), std::invalid_argument);
  EXPECT_EQ(math_context(0), math_context::UNLIMITED);
  EXPECT_EQ(math_context(5).get_rounding_mode(), round_mode::HALF_UP);
  EXPECT_EQ(math_context::DECIMAL32, math_context(7, round_mode::HALF_EVEN));
  EXPECT_EQ(math_context::DECIMAL64.precision(), 16);
  EXPECT_EQ(math_context::DECIMAL128, math_context(34, round_mode::HALF_EVEN));
  EXPECT_TRUE(math_context(7) != math_context::DECIMAL32);
  EXPECT_NE(math_context(7), math_context(8));
  EXPECT_EQ(math_context(7, round_mode::DOWN).hash_code(), 7 + 59);
}

TEST(MathContext, CopyAndMove) {
  math_context source(math_context::DECIMAL64);
  math_context copy(0);
  copy = source;
  math_context moved(std::move(source));
  EXPECT_EQ(source, math_context::UNLIMITED);  // NOLINT(bugprone-use-after-move)
  EXPECT_EQ(moved, copy);
  source = std::move(moved);
  EXPECT_EQ(moved, math_context::UNLIMITED);  // NOLINT(bugprone-use-after-move)
  EXPECT_EQ(source, math_context::DECIMAL64);
  EXPECT_EQ(source.hash_code(), copy.hash_code());
  math_context self(4, round_mode::DOWN);
  self = self;
  EXPECT_EQ(self, math_context(4, round_mode::DOWN));
  math_context& alias = self;
  alias = std::move(self);
  EXPECT_EQ(self, math_context(4, round_mode::DOWN));  // NOLINT(bugprone-use-after-move)
}
