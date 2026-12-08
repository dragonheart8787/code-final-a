// Random stress tests: many seeds and populations, including the full 1920
// map, with every per-turn invariant checked on every turn.
#include <vector>

#include "test_framework.hpp"
#include "test_support.hpp"

using namespace testsupport;

namespace {

struct Population {
  int producers;
  int consumers;
};

// Run `turns` turns, checking all invariants after each one.
void RunChecked(std::uint32_t seed, Population population, int turns) {
  ClassicWorld world = MakeWorld(seed);
  world.PopulateRandom(population.producers, population.consumers);
  CheckConsistent(world);
  int max_id_ever = 0;
  for (int t = 0; t < turns; ++t) {
    const Before before = TakeBefore(world, max_id_ever);
    const TurnStats stats = world.Step();
    CheckTurn(before, world, stats);
    for (const auto& entry : world.creatures())
      max_id_ever = std::max(max_id_ever, entry.first);
    max_id_ever = std::max(max_id_ever, before.max_id);
  }
}

}  // namespace

TEST(stress_mixed_populations_many_seeds) {
  const Population populations[] = {
      {0, 0},   {1, 0},     {0, 1},    {5, 5},    {100, 20},  {300, 300},
      {20, 800}, {1000, 10}, {1500, 420}, {60, 60}, {400, 5},  {200, 100}};
  for (const Population p : populations) {
    for (std::uint32_t seed = 1; seed <= static_cast<std::uint32_t>(8 / kDivisor); ++seed) {
      RunChecked(seed, p, 100);
    }
  }
}

// SPEC 10: 1920 creatures, and very dense maps.
TEST(stress_full_map_1920_and_dense_maps) {
  const Population populations[] = {{1920, 0}, {0, 1920},   {960, 960},
                                    {1900, 20}, {1800, 100}, {1700, 220}};
  for (const Population p : populations) {
    for (std::uint32_t seed = 1; seed <= 2; ++seed) {
      RunChecked(seed, p, 120);
    }
  }
}

// Long run: nothing grows without bound, the map stays valid, and the
// population never exceeds the 1920 cells. (Memory leaks are checked by
// running this whole suite under AddressSanitizer / LeakSanitizer in CI.)
TEST(long_run_stays_bounded_and_consistent) {
  for (std::uint32_t seed = 1; seed <= 2; ++seed) {
    ClassicWorld world = MakeWorld(seed);
    world.PopulateRandom(200, 60);
    int max_total = 0;
    for (int t = 1; t <= 5000 / kDivisor; ++t) {
      world.Step();
      max_total = std::max(max_total, world.TotalCount());
      CHECK(world.TotalCount() <= kRows * kCols);
      if (t % 250 == 0) CheckConsistent(world);
    }
    CheckConsistent(world);
    CHECK(max_total <= kRows * kCols);
  }
}

// The rules imply that a consumer's breeding after a meal can never fail and
// that no creature that just moved can fail to breed. This runs a lot of
// turns and asserts the counters of such failures stay at zero. (If a
// counterexample ever shows up, docs/ASSUMPTIONS.md must be corrected.)
TEST(breeding_after_a_move_never_fails) {
  long total_attempts_after_move = 0;
  for (std::uint32_t seed = 1; seed <= static_cast<std::uint32_t>(30 / kDivisor); ++seed) {
    ClassicWorld world = MakeWorld(seed);
    world.PopulateRandom(500, 200);
    for (int t = 0; t < 150; ++t) {
      const TurnStats stats = world.Step();
      CHECK_EQ(stats.breed_failed_after_move, 0);
      CHECK_EQ(stats.consumer_breed_failed, 0);
      total_attempts_after_move += stats.producers_born + stats.consumers_born;
    }
  }
  CHECK(total_attempts_after_move > 1000 / kDivisor);  // really exercised births
}
