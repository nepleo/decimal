#include <gtest/gtest.h>

#include <decimal/decimal.h>

#include <cstdint>
#include <initializer_list>
#include <limits>
#include <stdexcept>
#include <utility>

namespace {

bool equals(const jarray<std::int32_t>& actual, std::initializer_list<std::int32_t> expected) {
  if (actual.length() != static_cast<std::int32_t>(expected.size())) {
    return false;
  }

  std::int32_t index = 0;
  for (std::int32_t value : expected) {
    if (actual[index++] != value) {
      return false;
    }
  }
  return true;
}

TEST(JArray, ConstructionAndAccess) {
  jarray<std::int32_t> empty;
  EXPECT_TRUE(empty.length() == 0);
  EXPECT_TRUE(empty.empty());
  EXPECT_TRUE(empty.data() == nullptr);
  EXPECT_TRUE(empty.begin() == nullptr);
  EXPECT_TRUE(empty.end() == nullptr);

  jarray<std::int32_t> zero_length(0);
  EXPECT_TRUE(zero_length.empty());
  EXPECT_TRUE(zero_length.data() == nullptr);

  jarray<std::int32_t> sized(3);
  EXPECT_TRUE(sized.length() == 3);
  EXPECT_FALSE(sized.empty());
  EXPECT_TRUE(equals(sized, {0, 0, 0}));
  EXPECT_TRUE(sized.begin() == sized.data());
  EXPECT_TRUE(sized.end() == sized.data() + sized.length());

  sized[0] = 10;
  sized[1] = 20;
  sized[2] = 30;
  const jarray<std::int32_t>& const_sized = sized;
  EXPECT_TRUE(const_sized[1] == 20);
  EXPECT_TRUE(const_sized.data() == sized.data());
  EXPECT_TRUE(const_sized.begin() == const_sized.data());
  EXPECT_TRUE(const_sized.end() == const_sized.data() + const_sized.length());

  std::int32_t sum = 0;
  for (std::int32_t value : const_sized) {
    sum += value;
  }
  EXPECT_TRUE(sum == 60);

  const jarray<std::int32_t> initialized{4, 5, 6};
  EXPECT_TRUE(equals(initialized, {4, 5, 6}));
}

TEST(JArray, CopyAndMove) {
  jarray<std::int32_t> source{1, 2, 3};
  jarray<std::int32_t> copy(source);
  EXPECT_TRUE(equals(copy, {1, 2, 3}));
  EXPECT_TRUE(copy.data() != source.data());
  source[0] = 9;
  EXPECT_TRUE(equals(copy, {1, 2, 3}));

  jarray<std::int32_t> assigned{7};
  assigned = source;
  EXPECT_TRUE(equals(assigned, {9, 2, 3}));
  EXPECT_TRUE(assigned.data() != source.data());
  source[1] = 8;
  EXPECT_TRUE(equals(assigned, {9, 2, 3}));

  std::int32_t* assigned_data = assigned.data();
  assigned = assigned;
  EXPECT_TRUE(equals(assigned, {9, 2, 3}));
  EXPECT_TRUE(assigned.data() == assigned_data);

  std::int32_t* source_data = source.data();
  jarray<std::int32_t> moved(std::move(source));
  EXPECT_TRUE(equals(moved, {9, 8, 3}));
  EXPECT_TRUE(moved.data() == source_data);
  EXPECT_TRUE(source.empty());  // NOLINT(bugprone-use-after-move)
  EXPECT_TRUE(source.data() == nullptr);

  jarray<std::int32_t> move_assigned{4, 5};
  std::int32_t* moved_data = moved.data();
  move_assigned = std::move(moved);
  EXPECT_TRUE(equals(move_assigned, {9, 8, 3}));
  EXPECT_TRUE(move_assigned.data() == moved_data);
  EXPECT_TRUE(moved.empty());  // NOLINT(bugprone-use-after-move)
  EXPECT_TRUE(moved.data() == nullptr);

  std::int32_t* move_assigned_data = move_assigned.data();
  move_assigned = std::move(move_assigned);
  EXPECT_TRUE(equals(move_assigned, {9, 8, 3}));
  EXPECT_TRUE(move_assigned.data() == move_assigned_data);
}

TEST(JArray, AllocationFillAndSwap) {
  jarray<std::int32_t> values{1, 2, 3};
  values.alloc(4);
  EXPECT_TRUE(equals(values, {0, 0, 0, 0}));

  values.fill(7);
  EXPECT_TRUE(equals(values, {7, 7, 7, 7}));
  values.fill(1, 3, 9);
  EXPECT_TRUE(equals(values, {7, 9, 9, 7}));
  values.fill(2, 2, 5);
  EXPECT_TRUE(equals(values, {7, 9, 9, 7}));

  jarray<std::int32_t> other{10, 11};
  std::int32_t* values_data = values.data();
  std::int32_t* other_data = other.data();
  values.swap(other);
  EXPECT_TRUE(equals(values, {10, 11}));
  EXPECT_TRUE(equals(other, {7, 9, 9, 7}));
  EXPECT_TRUE(values.data() == other_data);
  EXPECT_TRUE(other.data() == values_data);

  values.alloc(0);
  EXPECT_TRUE(values.empty());
  EXPECT_TRUE(values.data() == nullptr);
  values.fill(3);
}

TEST(JArray, CopyOperations) {
  const jarray<std::int32_t> original{1, 2, 3};

  jarray<std::int32_t> shortened = original.copy_of(2);
  EXPECT_TRUE(equals(shortened, {1, 2}));
  jarray<std::int32_t> extended = original.copy_of(5);
  EXPECT_TRUE(equals(extended, {1, 2, 3, 0, 0}));
  EXPECT_TRUE(original.copy_of(0).empty());

  jarray<std::int32_t> range = original.copy_of_range(1, 3);
  EXPECT_TRUE(equals(range, {2, 3}));
  jarray<std::int32_t> extended_range = original.copy_of_range(1, 5);
  EXPECT_TRUE(equals(extended_range, {2, 3, 0, 0}));
  EXPECT_TRUE(original.copy_of_range(3, 3).empty());
  EXPECT_TRUE(equals(original.copy_of_range(3, 5), {0, 0}));

  jarray<std::int32_t> cloned = original.clone();
  EXPECT_TRUE(equals(cloned, {1, 2, 3}));
  EXPECT_TRUE(cloned.data() != original.data());
  cloned[0] = 8;
  EXPECT_TRUE(equals(original, {1, 2, 3}));
}

TEST(JArray, JarrayCopy) {
  const jarray<std::int32_t> source{1, 2, 3, 4};
  jarray<std::int32_t> destination{9, 9, 9, 9, 9};
  jarray_copy(source, 1, destination, 2, 3);
  EXPECT_TRUE(equals(destination, {9, 9, 2, 3, 4}));

  jarray<std::int32_t> overlap{1, 2, 3, 4, 5};
  jarray_copy(overlap, 0, overlap, 1, 4);
  EXPECT_TRUE(equals(overlap, {1, 1, 2, 3, 4}));
  overlap = jarray<std::int32_t>{1, 2, 3, 4, 5};
  jarray_copy(overlap, 1, overlap, 0, 4);
  EXPECT_TRUE(equals(overlap, {2, 3, 4, 5, 5}));

  jarray_copy(source, source.length(), destination, destination.length(), 0);
  EXPECT_TRUE(equals(destination, {9, 9, 2, 3, 4}));

  EXPECT_THROW(jarray_copy(source, -1, destination, 0, 1), std::out_of_range);
  EXPECT_THROW(jarray_copy(source, 0, destination, -1, 1), std::out_of_range);
  EXPECT_THROW(jarray_copy(source, 0, destination, 0, -1), std::out_of_range);
  EXPECT_THROW(jarray_copy(source, 2, destination, 0, 3), std::out_of_range);
  EXPECT_THROW(jarray_copy(source, 0, destination, 4, 2), std::out_of_range);
  EXPECT_THROW(jarray_copy(source, (std::numeric_limits<std::int32_t>::max)(), destination, 0,
                (std::numeric_limits<std::int32_t>::max)()), std::out_of_range);
}

TEST(JArray, SelfAssignCopyOfAndFillRange) {
  jarray<std::int32_t> values{1, 2, 3, 4};
  values = values;
  EXPECT_TRUE(equals(values, {1, 2, 3, 4}));
  jarray<std::int32_t> moved{5, 6};
  moved = std::move(moved);
  EXPECT_TRUE(moved.length() >= 0);

  const jarray<std::int32_t> source{9, 8, 7, 6, 5};
  EXPECT_TRUE(equals(source.copy_of(3), {9, 8, 7}));
  EXPECT_TRUE(equals(source.copy_of(7), {9, 8, 7, 6, 5, 0, 0}));
  EXPECT_TRUE(equals(source.copy_of_range(1, 4), {8, 7, 6}));
  EXPECT_TRUE(equals(source.copy_of_range(4, 4), {}));
  EXPECT_TRUE(equals(source.copy_of_range(3, 8), {6, 5, 0, 0, 0}));

  jarray<std::int32_t> filled{0, 0, 0, 0, 0};
  filled.fill(1, 4, 7);
  EXPECT_TRUE(equals(filled, {0, 7, 7, 7, 0}));
  filled.fill(2, 2, 9);
  EXPECT_TRUE(equals(filled, {0, 7, 7, 7, 0}));
  EXPECT_EQ(filled[0], 0);
  EXPECT_EQ(filled[4], 0);
  const jarray<std::int32_t>& view = filled;
  EXPECT_EQ(view[1], 7);
}

TEST(JArray, EmptyConstEndAndWordSelfAssign) {
  const jarray<std::int32_t> empty;
  EXPECT_TRUE(empty.end() == nullptr);
  EXPECT_TRUE(empty.begin() == nullptr);
  jarray<std::int32_t> blank;
  EXPECT_EQ(blank.copy_of(3).length(), 3);
  EXPECT_TRUE(blank.copy_of(0).empty());
  EXPECT_TRUE(blank.copy_of_range(0, 0).empty());
  EXPECT_EQ(blank.copy_of_range(0, 2).length(), 2);
  EXPECT_TRUE(jarray<std::int32_t>(blank).empty());
  const std::initializer_list<std::int32_t> none{};
  jarray<std::int32_t> from_empty(none);
  EXPECT_TRUE(from_empty.empty());
  from_empty.fill(1);

  jarray<std::uint32_t> words{1u, 2u, 3u};
  words = words;
  EXPECT_EQ(words[0], 1u);
  words = std::move(words);
  EXPECT_EQ(words.length(), 3);
  const jarray<std::uint32_t> words_empty;
  EXPECT_TRUE(words_empty.end() == nullptr);
  jarray<std::uint32_t> words_blank;
  EXPECT_EQ(words_blank.copy_of(2).length(), 2);
  EXPECT_TRUE(words_blank.copy_of_range(0, 0).empty());
  words_blank.fill(4u);
}

}  // namespace
