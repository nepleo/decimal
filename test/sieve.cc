#include <decimal/decimal.h>
#include <gtest/gtest.h>

#include <random>

TEST(BitSieve, OddCandidatesAndWordBoundaries) {
  const auto& small = bit_sieve::small_sieve();
  EXPECT_TRUE(small.get(0));   // 1
  EXPECT_FALSE(small.get(1));  // 3
  EXPECT_TRUE(small.get(4));   // 9
  EXPECT_EQ(bit_sieve::unit_index(63), 0);
  EXPECT_EQ(bit_sieve::unit_index(64), 1);
  EXPECT_EQ(bit_sieve::bit(63), UINT64_C(1) << 63);
  EXPECT_EQ(bit_sieve::bit(64), 1u);
  bit_sieve sieve;
  sieve.bits_.fill(0);
  sieve.sieve_single(70, 62, 2);
  EXPECT_TRUE(sieve.get(62));
  EXPECT_TRUE(sieve.get(64));
  EXPECT_FALSE(sieve.get(70));
  EXPECT_EQ(sieve.sieve_search(64, 62), 63);
  sieve.set(63);
  EXPECT_EQ(sieve.sieve_search(64, 62), -1);
  EXPECT_EQ(sieve.sieve_search(64, 64), -1);
}

TEST(BitSieve, RetrieveRespectsCandidateCount) {
  std::mt19937_64 random(42);
  const bigint base("100000");
  bigint result;
  bit_sieve candidates(base, 64);
  ASSERT_TRUE(candidates.retrieve(result, base, 40, &random));
  EXPECT_EQ(result.to_string(), "100003");
  // Only 100001 is in range. Padding bits must never introduce 100003.
  bit_sieve one(base, 1);
  EXPECT_FALSE(one.retrieve(result, base, 40, &random));
}
