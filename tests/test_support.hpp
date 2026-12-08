// Helpers shared by the Classic tests.
//
// The consistency and per-turn checks here are written ONLY against the
// public read-only interface of ClassicWorld and use the teacher's numbers
// (4) as literals. They do not call any "validate" function inside the
// library, so a bug in the library cannot hide itself.
#pragma once

#include <algorithm>
#include <cstdlib>
#include <map>
#include <string>

#include "classic/classic_world.hpp"
#include "test_framework.hpp"

// Sanitizer builds are much slower; CMake sets ECOSIM_TEST_DIVISOR=4 there so
// the big loops in the stress tests shrink. In normal builds it is 1.
#ifndef ECOSIM_TEST_DIVISOR
#define ECOSIM_TEST_DIVISOR 1
#endif

namespace testsupport {

constexpr int kDivisor = ECOSIM_TEST_DIVISOR;

using ecosim::ClassicConfig;
using ecosim::ClassicWorld;
using ecosim::Creature;
using ecosim::Kind;
using ecosim::kCols;
using ecosim::kRows;
using ecosim::TurnStats;

// The teacher's rule numbers, written as literals on purpose.
constexpr int kTeacherBreedPeriod = 4;
constexpr int kTeacherHungerLimit = 4;

inline ClassicWorld MakeWorld(std::uint32_t seed) {
  return ClassicWorld(ClassicConfig{}, seed);
}

inline int CountEmptyCells(const ClassicWorld& world) {
  int empty = 0;
  for (int r = 0; r < kRows; ++r)
    for (int c = 0; c < kCols; ++c)
      if (world.CellAt(r, c) == 0) ++empty;
  return empty;
}

// Fill every empty cell with a creature of `kind`; returns how many were added.
inline int FillEmptyCells(ClassicWorld& world, Kind kind) {
  int added = 0;
  for (int r = 0; r < kRows; ++r)
    for (int c = 0; c < kCols; ++c)
      if (world.CellAt(r, c) == 0 && world.PlaceCreature(kind, r, c) != 0)
        ++added;
  return added;
}

// Remove every creature except `keep_id`.
inline void RemoveAllExcept(ClassicWorld& world, int keep_id) {
  std::vector<int> ids;
  for (const auto& entry : world.creatures())
    if (entry.first != keep_id) ids.push_back(entry.first);
  for (int id : ids) world.RemoveCreature(id);
}

// Map and creature list must describe exactly the same world.
inline void CheckConsistent(const ClassicWorld& world) {
  int occupied_cells = 0;
  for (int r = 0; r < kRows; ++r) {
    for (int c = 0; c < kCols; ++c) {
      const int id = world.CellAt(r, c);
      if (id == 0) continue;
      ++occupied_cells;
      const Creature* creature = world.Find(id);
      REQUIRE(creature != nullptr);                 // map ID exists in list
      CHECK_EQ(creature->row, r);                   // and knows its cell
      CHECK_EQ(creature->col, c);
    }
  }
  CHECK_EQ(occupied_cells, static_cast<int>(world.creatures().size()));
  for (const auto& entry : world.creatures()) {
    const Creature& creature = entry.second;
    CHECK_EQ(creature.id, entry.first);
    CHECK(creature.id > 0);
    CHECK(creature.row >= 0 && creature.row < kRows);
    CHECK(creature.col >= 0 && creature.col < kCols);
    CHECK_EQ(world.CellAt(creature.row, creature.col), creature.id);
    CHECK(creature.age >= 0);
    CHECK(creature.breed_timer >= 0);
    CHECK(creature.hunger >= 0);
    if (creature.kind == Kind::kProducer) {
      CHECK_EQ(creature.hunger, 0);
    } else {
      CHECK_EQ(creature.breed_timer, 0);
      CHECK(creature.hunger < kTeacherHungerLimit);  // alive => not yet 4
    }
  }
  CHECK_EQ(world.Count(Kind::kProducer) + world.Count(Kind::kConsumer),
           world.TotalCount());
}

inline int Chebyshev(const Creature& a, const Creature& b) {
  return std::max(std::abs(a.row - b.row), std::abs(a.col - b.col));
}

// Remembers the world before a turn so that CheckTurn can compare.
struct Before {
  std::map<int, Creature> creatures;
  int turn = 0;
  int max_id = 0;
};

inline Before TakeBefore(const ClassicWorld& world, int max_id_ever) {
  Before before;
  before.creatures = world.creatures();
  before.turn = world.turn();
  before.max_id = max_id_ever;
  for (const auto& entry : before.creatures)
    before.max_id = std::max(before.max_id, entry.first);
  return before;
}

// Per-turn invariants. `after` is the world after Step() returned `stats`.
inline void CheckTurn(const Before& before, const ClassicWorld& after,
                      const TurnStats& stats) {
  CheckConsistent(after);

  CHECK_EQ(stats.turn, before.turn + 1);
  CHECK_EQ(after.turn(), before.turn + 1);

  int p_before = 0;
  int c_before = 0;
  for (const auto& entry : before.creatures)
    (entry.second.kind == Kind::kProducer ? p_before : c_before)++;

  // P' = P + producer births - eaten;  C' = C + consumer births - starved.
  CHECK_EQ(after.Count(Kind::kProducer),
           p_before + stats.producers_born - stats.producers_eaten);
  CHECK_EQ(after.Count(Kind::kConsumer),
           c_before + stats.consumers_born - stats.consumers_starved);
  CHECK_EQ(stats.producers, after.Count(Kind::kProducer));
  CHECK_EQ(stats.consumers, after.Count(Kind::kConsumer));

  int producers_gone = 0;
  int consumers_gone = 0;
  int producers_reset = 0;   // survivors whose breed timer went back to 0
  int consumers_fed = 0;     // survivors whose hunger went back to 0
  int producers_new = 0;
  int consumers_new = 0;

  for (const auto& entry : before.creatures) {
    const Creature& old_state = entry.second;
    const Creature* now = after.Find(entry.first);
    if (now == nullptr) {
      if (old_state.kind == Kind::kProducer) {
        ++producers_gone;  // can only have been eaten
      } else {
        ++consumers_gone;  // can only have starved: hunger was 3, now 4
        CHECK_EQ(old_state.hunger, kTeacherHungerLimit - 1);
      }
      continue;
    }
    CHECK(now->kind == old_state.kind);
    CHECK_EQ(now->age, old_state.age + 1);    // acted exactly once
    CHECK(Chebyshev(*now, old_state) <= 1);   // moved at most one step
    if (old_state.kind == Kind::kProducer) {
      if (now->breed_timer == 0) {
        ++producers_reset;
      } else {
        CHECK_EQ(now->breed_timer, old_state.breed_timer + 1);
      }
      // A producer whose timer reached 4 either bred (reset) or failed (kept).
      if (old_state.breed_timer + 1 < kTeacherBreedPeriod) {
        CHECK_EQ(now->breed_timer, old_state.breed_timer + 1);
      }
    } else {
      if (now->hunger == 0) {
        ++consumers_fed;
      } else {
        CHECK_EQ(now->hunger, old_state.hunger + 1);
      }
    }
  }

  for (const auto& entry : after.creatures()) {
    if (before.creatures.count(entry.first) != 0) continue;
    const Creature& born = entry.second;
    CHECK(born.id > before.max_id);   // IDs are never reused
    CHECK_EQ(born.age, 0);            // did not act in its birth turn
    CHECK_EQ(born.breed_timer, 0);
    CHECK_EQ(born.hunger, 0);
    (born.kind == Kind::kProducer ? producers_new : consumers_new)++;
  }

  // A producer born in the producer phase may be eaten in the consumer phase
  // of the SAME turn. It is neither in `before` nor in `after`, so it shows up
  // only in the counters. Let X be the number of such producers:
  //   eaten = (old producers gone) + X      born = (new producers alive) + X
  CHECK(producers_gone <= stats.producers_eaten);
  CHECK(producers_new <= stats.producers_born);
  CHECK_EQ(stats.producers_eaten - producers_gone,
           stats.producers_born - producers_new);
  // Consumers are never eaten and newborn consumers do not act, so for them
  // the counters match the before/after comparison exactly.
  CHECK_EQ(consumers_gone, stats.consumers_starved);
  CHECK_EQ(consumers_new, stats.consumers_born);
  // A parent that bred and was then eaten is not a survivor, hence <=.
  CHECK(producers_reset <= stats.producers_born);
  CHECK_EQ(consumers_fed, stats.producers_eaten);   // one meal per eaten one

  // Consequences of the rules (docs/ASSUMPTIONS.md): breeding after a move
  // always has room, so it can never fail for a creature that moved, and a
  // consumer can never fail to breed after eating.
  CHECK_EQ(stats.breed_failed_after_move, 0);
  CHECK_EQ(stats.consumer_breed_failed, 0);
}

}  // namespace testsupport
