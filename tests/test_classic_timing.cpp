// Time semantics of Classic Mode, on hand-placed scenarios.
// Every expected number below was worked out by hand from SPEC.md section 3/4
// and the task rules (turns start at 1; creatures born in turn t first act in
// turn t+1; producers breed when their timer reaches 4; consumers die when
// their hunger reaches 4). None of them was copied from program output.
#include <vector>

#include "test_framework.hpp"
#include "test_support.hpp"

using namespace testsupport;

namespace {

// Lone creature in the middle of the map, far from every edge.
constexpr int kMidRow = 12;
constexpr int kMidCol = 40;

}  // namespace

TEST(turn_counter_starts_at_one) {
  ClassicWorld world = MakeWorld(1);
  CHECK_EQ(world.turn(), 0);
  const TurnStats first = world.Step();
  CHECK_EQ(first.turn, 1);
  CHECK_EQ(world.turn(), 1);
}

TEST(initial_creatures_have_age_and_counters_zero) {
  ClassicWorld world = MakeWorld(5);
  world.PopulateRandom(30, 20);
  for (const auto& entry : world.creatures()) {
    CHECK_EQ(entry.second.age, 0);
    CHECK_EQ(entry.second.breed_timer, 0);
    CHECK_EQ(entry.second.hunger, 0);
  }
}

// SPEC 3.3: a producer breeds in its 4th turn. The initial producer therefore
// breeds in turns 4, 8, 12; each breeding turn doubles a family that has had
// time to mature. Population after each of turns 1..12 must be:
//   turn:  1 2 3 4 5 6 7 8 9 10 11 12
//   count: 1 1 1 2 2 2 2 4 4 4  4  8
// (children born in turn t act first in turn t+1, so the child of turn 4 breeds
// in turn 8, and the children of turn 8 breed in turn 12.)
// 8 producers can never fill all 8 neighbours of one cell and the map edge is
// far away, so breeding cannot fail in this scenario for any seed.
TEST(producer_breeds_on_turns_4_8_12) {
  const int expected[12] = {1, 1, 1, 2, 2, 2, 2, 4, 4, 4, 4, 8};
  for (std::uint32_t seed = 1; seed <= 50; ++seed) {
    ClassicWorld world = MakeWorld(seed);
    REQUIRE(world.PlaceCreature(Kind::kProducer, kMidRow, kMidCol) != 0);
    for (int turn = 1; turn <= 12; ++turn) {
      world.Step();
      CHECK_EQ(world.Count(Kind::kProducer), expected[turn - 1]);
      CHECK_EQ(world.Count(Kind::kConsumer), 0);
    }
  }
}

TEST(producer_moves_every_turn_when_there_is_room) {
  ClassicWorld world = MakeWorld(3);
  const int id = world.PlaceCreature(Kind::kProducer, kMidRow, kMidCol);
  for (int turn = 1; turn <= 3; ++turn) {
    const Creature before = *world.Find(id);
    world.Step();
    const Creature& after = *world.Find(id);
    CHECK_EQ(Chebyshev(before, after), 1);  // exactly one step, never stays
    CHECK_EQ(after.age, turn);
    CHECK_EQ(after.breed_timer, turn);      // 1, 2, 3 -> not yet breeding
  }
  CHECK_EQ(world.Count(Kind::kProducer), 1);
}

TEST(newborn_producer_does_not_act_in_its_birth_turn) {
  ClassicWorld world = MakeWorld(11);
  const int parent = world.PlaceCreature(Kind::kProducer, kMidRow, kMidCol);
  for (int i = 0; i < 4; ++i) world.Step();
  REQUIRE(world.TotalCount() == 2);
  int child = 0;
  for (const auto& entry : world.creatures())
    if (entry.first != parent) child = entry.first;
  REQUIRE(child != 0);
  // Born in turn 4: it has not acted yet.
  CHECK_EQ(world.Find(child)->age, 0);
  CHECK_EQ(world.Find(child)->breed_timer, 0);
  CHECK_EQ(world.Find(parent)->breed_timer, 0);  // parent reset at turn 4
  // First action in turn 5.
  world.Step();
  CHECK_EQ(world.Find(child)->age, 1);
  CHECK_EQ(world.Find(child)->breed_timer, 1);
  CHECK_EQ(world.Find(parent)->breed_timer, 1);
}

// SPEC 3.4: a consumer that never eats is alive at the end of turn 3 and dies
// in turn 4. Hunger after turns 1, 2, 3 is 1, 2, 3.
TEST(lone_consumer_starves_in_turn_4) {
  for (std::uint32_t seed = 1; seed <= 20; ++seed) {
    ClassicWorld world = MakeWorld(seed);
    const int id = world.PlaceCreature(Kind::kConsumer, kMidRow, kMidCol);
    for (int turn = 1; turn <= 3; ++turn) {
      const TurnStats stats = world.Step();
      REQUIRE(world.Find(id) != nullptr);  // still alive
      CHECK_EQ(world.Find(id)->hunger, turn);
      CHECK_EQ(stats.consumers_starved, 0);
      CHECK_EQ(world.Count(Kind::kConsumer), 1);
    }
    const TurnStats fourth = world.Step();
    CHECK(world.Find(id) == nullptr);       // dead at turn 4
    CHECK_EQ(fourth.consumers_starved, 1);
    CHECK_EQ(fourth.consumers, 0);
    CHECK(world.IsExtinct());
    CHECK_EQ(CountEmptyCells(world), kRows * kCols);
  }
}

// Surviving turn 4 by eating in turn 4. After 3 hungry turns we fill every
// empty cell with a producer (producers on a full map cannot move), so the
// consumer is certain to find food in turn 4.
TEST(consumer_that_eats_in_turn_4_survives) {
  for (std::uint32_t seed = 1; seed <= 20; ++seed) {
    ClassicWorld world = MakeWorld(seed);
    const int id = world.PlaceCreature(Kind::kConsumer, kMidRow, kMidCol);
    for (int i = 0; i < 3; ++i) world.Step();
    REQUIRE(world.Find(id) != nullptr);
    CHECK_EQ(world.Find(id)->hunger, 3);

    CHECK_EQ(FillEmptyCells(world, Kind::kProducer), kRows * kCols - 1);
    const TurnStats fourth = world.Step();

    REQUIRE(world.Find(id) != nullptr);          // survived
    CHECK_EQ(world.Find(id)->hunger, 0);         // timer reset by the meal
    CHECK_EQ(fourth.producers_eaten, 1);
    CHECK_EQ(fourth.consumers_starved, 0);
  }
}

// Eating really resets the clock: eat in turn 2, then get no more food.
// Hunger after turns 3, 4, 5 is 1, 2, 3 (alive); the consumer dies in turn 6.
// (If the meal did not reset the timer it would die in turn 5.)
TEST(eating_resets_the_hunger_clock) {
  for (std::uint32_t seed = 1; seed <= 20; ++seed) {
    ClassicWorld world = MakeWorld(seed);
    const int id = world.PlaceCreature(Kind::kConsumer, kMidRow, kMidCol);
    world.Step();  // turn 1: hungry, hunger 1
    CHECK_EQ(world.Find(id)->hunger, 1);

    FillEmptyCells(world, Kind::kProducer);
    world.Step();  // turn 2: certain meal
    REQUIRE(world.Find(id) != nullptr);
    CHECK_EQ(world.Find(id)->hunger, 0);

    RemoveAllExcept(world, id);  // no more food, no children
    for (int turn = 3; turn <= 5; ++turn) {
      world.Step();
      REQUIRE(world.Find(id) != nullptr);
      CHECK_EQ(world.Find(id)->hunger, turn - 2);  // 1, 2, 3
    }
    const TurnStats sixth = world.Step();
    CHECK(world.Find(id) == nullptr);
    CHECK_EQ(sixth.consumers_starved, 1);
  }
}

// SPEC 3.4: after a successful meal the consumer tries to breed. On the full
// map the cell it just left is the only empty cell, so the child must appear
// exactly there.
TEST(consumer_breeds_after_eating_into_the_cell_it_left) {
  for (std::uint32_t seed = 1; seed <= 20; ++seed) {
    ClassicWorld world = MakeWorld(seed);
    const int parent = world.PlaceCreature(Kind::kConsumer, kMidRow, kMidCol);
    // Producers everywhere else; the map is full, so producers cannot move.
    FillEmptyCells(world, Kind::kProducer);
    const int max_id_before = world.creatures().rbegin()->first;
    const Creature parent_before = *world.Find(parent);

    const TurnStats stats = world.Step();

    CHECK_EQ(stats.producers_eaten, 1);
    CHECK_EQ(stats.consumers_born, 1);
    CHECK_EQ(stats.consumer_breed_failed, 0);
    CHECK_EQ(world.Count(Kind::kConsumer), 2);
    CHECK_EQ(world.Count(Kind::kProducer), kRows * kCols - 2);
    // The child sits in the parent's old cell.
    const int child = world.CellAt(parent_before.row, parent_before.col);
    REQUIRE(child != 0);
    CHECK(child > max_id_before);
    CHECK(world.Find(child)->kind == Kind::kConsumer);
    CHECK_EQ(world.Find(child)->age, 0);     // newborn: has not acted
    CHECK_EQ(world.Find(child)->hunger, 0);
    CHECK_EQ(CountEmptyCells(world), 0);

    // Next turn the child acts for the first time.
    world.Step();
    REQUIRE(world.Find(child) != nullptr);
    CHECK_EQ(world.Find(child)->age, 1);
  }
}

// Phase order: all producers act first, all consumers second.
// Scenario: producer P (timer 3) in the corner (0,0); one hole at (1,1); every
// other cell holds a consumer. In the producer phase P can only move to the
// hole, and its child can only go to the cell P left. Both producers then sit
// among consumers on a FULL map. In the consumer phase every consumer that
// still has a producer next to it has no other option than to eat it, so both
// producers are eaten, each meal produces one consumer child.
// Expected for every seed: producers born 1, eaten 2, producers left 0,
// consumers 1918 + 2 = 1920.
// (If consumers acted first, P would not be certain to breed before being
// eaten, and the numbers would depend on the seed.)
TEST(producers_act_before_consumers) {
  for (std::uint32_t seed = 1; seed <= 30; ++seed) {
    ClassicWorld world = MakeWorld(seed);
    const int producer = world.PlaceCreature(Kind::kProducer, 0, 0);
    world.SetCounters(producer, 3, 3, 0);
    // Every cell except (0,0) [producer] and (1,1) [hole] gets a consumer.
    for (int r = 0; r < kRows; ++r)
      for (int c = 0; c < kCols; ++c)
        if (!(r == 0 && c == 0) && !(r == 1 && c == 1))
          world.PlaceCreature(Kind::kConsumer, r, c);
    REQUIRE(world.TotalCount() == kRows * kCols - 1);

    const TurnStats stats = world.Step();

    CHECK_EQ(stats.producers_born, 1);
    CHECK_EQ(stats.producers_eaten, 2);
    CHECK_EQ(stats.producers, 0);
    CHECK_EQ(stats.consumers, kRows * kCols);
    CHECK_EQ(stats.consumers_born, 2);
    CHECK_EQ(stats.consumers_starved, 0);
  }
}

TEST(extinction_leaves_a_valid_empty_world_that_can_keep_stepping) {
  ClassicWorld world = MakeWorld(2);
  world.PlaceCreature(Kind::kConsumer, 5, 5);
  for (int i = 0; i < 4; ++i) world.Step();
  CHECK(world.IsExtinct());
  for (int i = 0; i < 5; ++i) {
    const TurnStats stats = world.Step();
    CHECK_EQ(stats.producers + stats.consumers, 0);
    CHECK_EQ(stats.producers_born + stats.consumers_born, 0);
  }
  CHECK_EQ(world.turn(), 9);
  CHECK(world.IsExtinct());
}
