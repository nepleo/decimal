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

TEST(BitSieve, WindowAdvanceAndShortPrimes) {
  EXPECT_THROW(bit_sieve::next(bigint("10"), 0, 10), std::invalid_argument);
  EXPECT_EQ(bigint("14").next_probable_prime().to_string(), "17");
  EXPECT_EQ(bigint::ZERO.next_probable_prime().to_string(), "2");
  EXPECT_THROW(bigint::get_prime_search_len(500000002), std::runtime_error);

  std::mt19937_64 random(1);
  const bigint two_bits = bigint::small_prime(2, 40, random);
  EXPECT_TRUE(two_bits.compare_to(bigint("2")) == 0 || two_bits.compare_to(bigint("3")) == 0);
  const bigint three_bits = bigint::small_prime(3, 40, random);
  EXPECT_TRUE(three_bits.compare_to(bigint("5")) == 0 || three_bits.compare_to(bigint("7")) == 0);

  // Exercise bit_sieve::next via the same window sizing next_probable_prime uses.
  const bigint even_start = bigint::ONE.shift_left(96);
  const auto window = bigint::get_prime_search_len(even_start.bit_length());
  const bigint found = bit_sieve::next(even_start, window, 40, &random);
  EXPECT_TRUE(found.is_probable_prime(40));
  EXPECT_GE(found.compare_to(even_start), 0);
  EXPECT_EQ(even_start.next_probable_prime().bit_length(), 97);
  EXPECT_EQ(bit_sieve::next(bigint("100000"), 1, 40, &random).to_string(), "100003");

  // Even base + tiny window: next() hops past composite-only windows.
  const auto hopped = bit_sieve::next(bigint("8"), 1, 5, nullptr);
  EXPECT_GT(hopped.signum(), 0);
  EXPECT_TRUE(hopped.is_probable_prime(5));
  const auto hopped_wider = bit_sieve::next(bigint("114"), 2, 5, nullptr);
  EXPECT_GT(hopped_wider.compare_to(bigint("114")), 0);
  EXPECT_TRUE(hopped_wider.is_probable_prime(5));
  bit_sieve short_window(bigint("24"), 2);
  bigint candidate;
  EXPECT_FALSE(short_window.retrieve(candidate, bigint("24"), 5, nullptr));
}
