// 64-bit FNV-1a hash, fed with explicitly little-endian bytes so the value
// does not depend on the platform's byte order or integer sizes.
// Used for per-turn state hashes (regression / reproducibility checks).
#pragma once

#include <cstdint>

namespace ecosim {

class Fnv1a64 {
 public:
  void AddU32(std::uint32_t value) {
    for (int i = 0; i < 4; ++i) {
      hash_ ^= static_cast<std::uint8_t>((value >> (8 * i)) & 0xFFu);
      hash_ *= kPrime;
    }
  }

  void AddU64(std::uint64_t value) {
    AddU32(static_cast<std::uint32_t>(value & 0xFFFFFFFFu));
    AddU32(static_cast<std::uint32_t>(value >> 32));
  }

  std::uint64_t value() const { return hash_; }

 private:
  static constexpr std::uint64_t kPrime = 1099511628211ULL;
  std::uint64_t hash_ = 14695981039346656037ULL;  // FNV offset basis
};

}  // namespace ecosim
