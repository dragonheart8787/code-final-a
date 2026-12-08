// Reproducibility: same seed -> same world, on every platform.
//
// IMPORTANT: golden hashes only prove that behaviour has NOT CHANGED since
// they were recorded (and, when CI passes on both Windows and Linux, that the
// platforms agree). They do NOT prove that the rules are correct; that is the
// job of the hand-written scenario tests.
#include <cstdint>
#include <vector>

#include "core/hash.hpp"
#include "test_framework.hpp"
#include "test_support.hpp"

using namespace testsupport;

namespace {

// Hash of world at turn 0 and after each of `turns` turns.
std::vector<std::uint64_t> HashTrace(std::uint32_t seed, int producers,
                                     int consumers, int turns) {
  ClassicWorld world = MakeWorld(seed);
  world.PopulateRandom(producers, consumers);
  std::vector<std::uint64_t> trace;
  trace.push_back(world.StateHash());
  for (int t = 0; t < turns; ++t) {
    world.Step();
    trace.push_back(world.StateHash());
  }
  return trace;
}

// One number summarising a whole trace (every per-turn hash is folded in).
std::uint64_t Fold(const std::vector<std::uint64_t>& trace) {
  ecosim::Fnv1a64 h;
  for (std::uint64_t value : trace) h.AddU64(value);
  return h.value();
}

}  // namespace

TEST(same_seed_gives_identical_state_every_turn) {
  const std::uint32_t seeds[] = {1, 2, 3, 12345, 4294967295u};
  for (std::uint32_t seed : seeds) {
    const std::vector<std::uint64_t> a = HashTrace(seed, 120, 40, 200);
    const std::vector<std::uint64_t> b = HashTrace(seed, 120, 40, 200);
    CHECK(a == b);
  }
}

TEST(different_seeds_give_different_worlds) {
  const std::vector<std::uint64_t> a = HashTrace(1, 120, 40, 50);
  const std::vector<std::uint64_t> b = HashTrace(2, 120, 40, 50);
  CHECK(a[0] != b[0]);  // different initial placement
  CHECK(a.back() != b.back());
}

TEST(state_hash_reacts_to_any_change) {
  ClassicWorld a = MakeWorld(1);
  ClassicWorld b = MakeWorld(1);
  a.PlaceCreature(Kind::kProducer, 5, 5);
  b.PlaceCreature(Kind::kProducer, 5, 5);
  CHECK_EQ(a.StateHash(), b.StateHash());
  b.SetCounters(1, 0, 1, 0);  // one counter differs
  CHECK(a.StateHash() != b.StateHash());
  ClassicWorld c = MakeWorld(1);
  c.PlaceCreature(Kind::kConsumer, 5, 5);  // kind differs
  CHECK(a.StateHash() != c.StateHash());
  ClassicWorld d = MakeWorld(1);
  d.PlaceCreature(Kind::kProducer, 5, 6);  // position differs
  CHECK(a.StateHash() != d.StateHash());
}

// ---- Golden values -----------------------------------------------------------
// Recorded from an actual run of this code, and ALSO reproduced exactly by the
// independent Python implementation scripts/crosscheck_classic.py (own
// Mersenne Twister, own rule code). If a rule is changed ON PURPOSE these must
// be re-recorded; if they change unexpectedly, behaviour changed (or Windows
// and Linux disagree).

TEST(golden_hashes_seed_1_sparse) {
  const std::vector<std::uint64_t> trace = HashTrace(1, 100, 30, 100);
  CHECK_EQ(trace[0], 0x2107349d3972130fULL);
  CHECK_EQ(trace[1], 0xb9daf590e210982fULL);
  CHECK_EQ(trace[10], 0xa65116f9828fa54dULL);
  CHECK_EQ(trace[50], 0xbd235fa56067125dULL);
  CHECK_EQ(trace[100], 0xb42810cd1e360287ULL);
  CHECK_EQ(Fold(trace), 0xcfccd99b722cb435ULL);
}

TEST(golden_hashes_seed_12345_dense) {
  const std::vector<std::uint64_t> trace = HashTrace(12345, 960, 960, 60);
  CHECK_EQ(trace[0], 0xe537c35ce174e4edULL);
  CHECK_EQ(trace[1], 0xc59ad875d7153e77ULL);
  CHECK_EQ(trace[10], 0x98db787a798f6febULL);
  CHECK_EQ(trace[60], 0x9a5816dbf325dc21ULL);
  CHECK_EQ(Fold(trace), 0x8e0365af754fbd3dULL);
}
