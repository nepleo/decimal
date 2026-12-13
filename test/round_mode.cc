#include <decimal/decimal.h>
#include <gtest/gtest.h>

#include <array>

TEST(RoundMode, IntegerMapping) {
  constexpr std::array modes{round_mode::UP, round_mode::DOWN, round_mode::CEILING, round_mode::FLOOR,
                             round_mode::HALF_UP, round_mode::HALF_DOWN, round_mode::HALF_EVEN, round_mode::UNNECESSARY};
  for (std::int32_t i = 0; i < 8; ++i) {
    EXPECT_EQ(value_of(i), modes[i]);
  }
  EXPECT_THROW(value_of(-1), std::invalid_argument);
  EXPECT_THROW(value_of(8), std::invalid_argument);
}
