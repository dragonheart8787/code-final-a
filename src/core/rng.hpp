// Seeded random numbers that give the same results on every platform.
//
// Why not std::uniform_int_distribution / std::shuffle?
// The C++ standard fixes the output of std::mt19937, but NOT how those
// helpers turn it into a number in [0, n) or a shuffle. MSVC, GCC and Clang
// differ, so the same seed would give different simulations. We only use the
// raw 32-bit mt19937 output and do the range reduction ourselves.
#pragma once

#include <cstdint>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ecosim {

class Rng {
 public:
  explicit Rng(std::uint32_t seed) : engine_(seed) {}

  // Next raw 32-bit value from std::mt19937 (portable by the standard).
  std::uint32_t NextU32() { return static_cast<std::uint32_t>(engine_()); }

  // Unbiased integer in [0, n). Requires n >= 1.
  // n == 1 returns 0 without consuming any random number.
  // Otherwise uses rejection sampling: values in the incomplete last block of
  // 2^32 are thrown away, so every result has exactly the same probability.
  std::uint32_t Below(std::uint32_t n) {
    if (n == 0) {
      throw std::invalid_argument("Rng::Below requires n >= 1");
    }
    if (n == 1) {
      return 0;
    }
    const std::uint64_t range = std::uint64_t{1} << 32;
    const std::uint64_t limit = range - (range % n);  // multiple of n
    std::uint32_t x = NextU32();
    while (x >= limit) {
      x = NextU32();
    }
    return x % n;
  }

  // Fisher-Yates shuffle: for i = n-1 down to 1, swap item i with a random
  // item in [0, i]. Every permutation is equally likely.
  template <typename T>
  void Shuffle(std::vector<T>& items) {
    for (std::size_t i = items.size(); i > 1; --i) {
      const std::size_t j = Below(static_cast<std::uint32_t>(i));
      std::swap(items[i - 1], items[j]);
    }
  }

 private:
  std::mt19937 engine_;
};

}  // namespace ecosim
