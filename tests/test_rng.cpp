// Tests for the portable random number helpers.
#include <cstdint>
#include <map>
#include <vector>

#include "core/hash.hpp"
#include "core/rng.hpp"
#include "test_framework.hpp"

using ecosim::Fnv1a64;
using ecosim::Rng;

// The C++ standard requires the 10000th output of a default-constructed
// std::mt19937 (seed 5489) to be 4123659995. If this fails, the platform's
// mt19937 is not the standard one and nothing else can be trusted.
TEST(mt19937_matches_the_standard) {
  Rng rng(5489);
  std::uint32_t value = 0;
  for (int i = 0; i < 10000; ++i) value = rng.NextU32();
  CHECK_EQ(value, 4123659995u);
}

TEST(same_seed_same_sequence_different_seed_differs) {
  Rng a(42);
  Rng b(42);
  Rng c(43);
  bool differs = false;
  for (int i = 0; i < 100; ++i) {
    const std::uint32_t x = a.NextU32();
    CHECK_EQ(x, b.NextU32());
    if (x != c.NextU32()) differs = true;
  }
  CHECK(differs);
}

TEST(below_stays_in_range) {
  Rng rng(1);
  const std::uint32_t bounds[] = {2, 3, 7, 8, 100, 1920, 0x80000001u, 0xFFFFFFFFu};
  for (std::uint32_t n : bounds) {
    for (int i = 0; i < 2000; ++i) CHECK(rng.Below(n) < n);
  }
}

TEST(below_one_returns_zero_and_consumes_nothing) {
  Rng a(9);
  Rng b(9);
  for (int i = 0; i < 10; ++i) CHECK_EQ(a.Below(1), 0u);
  CHECK_EQ(a.NextU32(), b.NextU32());  // a's stream was not advanced
}

TEST(below_zero_is_rejected) {
  Rng rng(1);
  CHECK_THROWS(rng.Below(0));
}

// The rejection step must really happen. For n = 0x80000001 almost half of
// all raw 32-bit values are >= limit (2^32 - (2^32 mod n) = n), so they must be
// skipped. We replay the raw stream with a second generator and compute the
// expected answer by hand: first raw value x < n gives x, otherwise draw again.
// A version that simply did `NextU32() % n` would give different answers.
TEST(below_skips_values_from_the_incomplete_block) {
  const std::uint32_t n = 0x80000001u;
  Rng under_test(31337);
  Rng raw(31337);
  int skipped_at_least_once = 0;
  for (int i = 0; i < 2000; ++i) {
    std::uint32_t x = raw.NextU32();
    bool skipped = false;
    while (x >= n) {  // limit == n for this n
      x = raw.NextU32();
      skipped = true;
    }
    if (skipped) ++skipped_at_least_once;
    CHECK_EQ(under_test.Below(n), x);
  }
  CHECK(skipped_at_least_once > 500);  // the rejection path was exercised
}

// Every value in [0, n) should come up about equally often. With a fixed seed
// this test is deterministic; the tolerance (+-5% of the expected count) is
// far wider than the real spread (about 1%), so it only fails on a real bias.
TEST(below_is_roughly_uniform) {
  Rng rng(2024);
  const std::uint32_t n = 6;
  const int draws = 60000;
  std::vector<int> counts(n, 0);
  for (int i = 0; i < draws; ++i) ++counts[rng.Below(n)];
  for (int count : counts) {
    CHECK(count > 9500 && count < 10500);
  }
}

TEST(shuffle_keeps_all_items) {
  Rng rng(5);
  std::vector<int> items;
  for (int i = 0; i < 100; ++i) items.push_back(i);
  rng.Shuffle(items);
  std::vector<bool> seen(100, false);
  for (int v : items) {
    REQUIRE(v >= 0 && v < 100);
    seen[static_cast<std::size_t>(v)] = true;
  }
  for (bool s : seen) CHECK(s);
  // And it actually moved things (probability of identity is 1/100!).
  bool moved = false;
  for (int i = 0; i < 100; ++i) if (items[static_cast<std::size_t>(i)] != i) moved = true;
  CHECK(moved);
}

// All 6 orderings of 3 items should appear about 10000 times out of 60000.
TEST(shuffle_is_roughly_uniform_over_permutations) {
  Rng rng(77);
  std::map<std::vector<int>, int> counts;
  for (int i = 0; i < 60000; ++i) {
    std::vector<int> items = {0, 1, 2};
    rng.Shuffle(items);
    ++counts[items];
  }
  CHECK_EQ(counts.size(), std::size_t{6});
  for (const auto& entry : counts) {
    CHECK(entry.second > 9500 && entry.second < 10500);
  }
}

TEST(shuffle_of_empty_and_single_item_consumes_no_random_numbers) {
  Rng a(3);
  Rng b(3);
  std::vector<int> empty;
  std::vector<int> one = {7};
  a.Shuffle(empty);
  a.Shuffle(one);
  CHECK_EQ(one[0], 7);
  CHECK_EQ(a.NextU32(), b.NextU32());
}

// Known-answer test for FNV-1a 64: hashing the bytes 00 00 00 00 ("AddU32(0)")
// is a fixed value that any correct FNV-1a gives.
TEST(fnv1a_known_value) {
  Fnv1a64 empty;
  CHECK_EQ(empty.value(), 14695981039346656037ULL);  // offset basis
  Fnv1a64 h;
  h.AddU32(0);
  // FNV-1a over four 0x00 bytes, computed by hand:
  std::uint64_t expected = 14695981039346656037ULL;
  for (int i = 0; i < 4; ++i) {
    expected ^= 0;
    expected *= 1099511628211ULL;
  }
  CHECK_EQ(h.value(), expected);
  // Byte order is fixed: 0x01020304 is fed as 04 03 02 01.
  Fnv1a64 x;
  x.AddU32(0x01020304u);
  std::uint64_t y = 14695981039346656037ULL;
  const unsigned char bytes[4] = {0x04, 0x03, 0x02, 0x01};
  for (unsigned char b : bytes) {
    y ^= b;
    y *= 1099511628211ULL;
  }
  CHECK_EQ(x.value(), y);
}
