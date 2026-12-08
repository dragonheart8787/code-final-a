// Boundaries, full map, competition for cells, and breeding without space.
// Expected values come from the rules, not from program output.
#include <map>
#include <utility>
#include <vector>

#include "core/direction.hpp"
#include "test_framework.hpp"
#include "test_support.hpp"

using namespace testsupport;
using ecosim::Cell;
using ecosim::kCells;
using ecosim::Neighbors;

TEST(map_has_24_rows_80_cols_1920_cells) {
  CHECK_EQ(kRows, 24);
  CHECK_EQ(kCols, 80);
  CHECK_EQ(kCells, 1920);
}

// ---- empty map -------------------------------------------------------------

TEST(empty_map_steps_without_trouble) {
  ClassicWorld world = MakeWorld(1);
  CHECK(world.IsExtinct());
  for (int i = 1; i <= 10; ++i) {
    const TurnStats stats = world.Step();
    CHECK_EQ(stats.turn, i);
    CHECK_EQ(stats.producers, 0);
    CHECK_EQ(stats.consumers, 0);
    CHECK_EQ(stats.producers_born + stats.consumers_born, 0);
    CHECK_EQ(stats.producers_eaten + stats.consumers_starved, 0);
  }
  CHECK_EQ(CountEmptyCells(world), kCells);
}

// ---- corners and borders ---------------------------------------------------

TEST(neighbour_counts_corner_3_edge_5_inside_8) {
  int corner_cells = 0, edge_cells = 0, inside_cells = 0;
  for (int r = 0; r < kRows; ++r) {
    for (int c = 0; c < kCols; ++c) {
      const std::vector<Cell> n = Neighbors(r, c);
      for (const Cell& cell : n) {
        CHECK(cell.row >= 0 && cell.row < kRows);
        CHECK(cell.col >= 0 && cell.col < kCols);
        CHECK(!(cell.row == r && cell.col == c));  // never itself
      }
      const bool row_edge = (r == 0 || r == kRows - 1);
      const bool col_edge = (c == 0 || c == kCols - 1);
      if (row_edge && col_edge) {
        CHECK_EQ(n.size(), std::size_t{3});
        ++corner_cells;
      } else if (row_edge || col_edge) {
        CHECK_EQ(n.size(), std::size_t{5});
        ++edge_cells;
      } else {
        CHECK_EQ(n.size(), std::size_t{8});
        ++inside_cells;
      }
    }
  }
  CHECK_EQ(corner_cells, 4);
  CHECK_EQ(edge_cells, 2 * (kRows - 2) + 2 * (kCols - 2));  // 196
  CHECK_EQ(inside_cells, (kRows - 2) * (kCols - 2));        // 1716
}

TEST(neighbour_order_follows_direction_numbers) {
  // Direction numbers: 0 1 2 / 7 X 3 / 6 5 4.  Inside the map, in order 0..7:
  const std::vector<Cell> n = Neighbors(10, 10);
  const int expected[8][2] = {{9, 9},  {9, 10},  {9, 11},  {10, 11},
                              {11, 11}, {11, 10}, {11, 9}, {10, 9}};
  REQUIRE(n.size() == 8);
  for (std::size_t i = 0; i < 8; ++i) {
    CHECK_EQ(n[i].row, expected[i][0]);
    CHECK_EQ(n[i].col, expected[i][1]);
  }
  // Top-left corner keeps only directions 3, 4, 5.
  const std::vector<Cell> corner = Neighbors(0, 0);
  REQUIRE(corner.size() == 3);
  CHECK(corner[0].row == 0 && corner[0].col == 1);  // 3
  CHECK(corner[1].row == 1 && corner[1].col == 1);  // 4
  CHECK(corner[2].row == 1 && corner[2].col == 0);  // 5
  // Bottom-right corner keeps only directions 0, 1, 7.
  const std::vector<Cell> last = Neighbors(kRows - 1, kCols - 1);
  REQUIRE(last.size() == 3);
  CHECK(last[0].row == kRows - 2 && last[0].col == kCols - 2);  // 0
  CHECK(last[1].row == kRows - 2 && last[1].col == kCols - 1);  // 1
  CHECK(last[2].row == kRows - 1 && last[2].col == kCols - 2);  // 7
}

// A lone creature in each corner / on each border moves to one of its legal
// neighbours (never off the map) and, over many seeds, all of them are used
// about equally often (uniform choice).
TEST(lone_creatures_on_borders_move_only_to_legal_cells_uniformly) {
  const std::vector<std::pair<int, int>> spots = {
      {0, 0}, {0, kCols - 1}, {kRows - 1, 0}, {kRows - 1, kCols - 1},
      {0, 40}, {23, 40}, {12, 0}, {12, 79}};
  const int seeds = 3000;
  for (const Kind kind : {Kind::kProducer, Kind::kConsumer}) {
    for (const auto& spot : spots) {
      const std::vector<Cell> legal = Neighbors(spot.first, spot.second);
      std::map<std::pair<int, int>, int> landed;
      for (int s = 1; s <= seeds; ++s) {
        ClassicWorld world = MakeWorld(static_cast<std::uint32_t>(s));
        const int id = world.PlaceCreature(kind, spot.first, spot.second);
        world.Step();
        const Creature* creature = world.Find(id);
        REQUIRE(creature != nullptr);  // one turn never kills a fresh consumer
        ++landed[{creature->row, creature->col}];
      }
      // Only legal neighbours were ever used, and each one was used.
      CHECK_EQ(landed.size(), legal.size());
      for (const Cell& cell : legal) {
        const int count = landed[{cell.row, cell.col}];
        const double expected = static_cast<double>(seeds) / static_cast<double>(legal.size());
        // +-20% of the expected count: far wider than random spread (about
        // 5%), so only a real bias can fail this.
        CHECK(count > expected * 0.8 && count < expected * 1.2);
      }
    }
  }
}

// ---- full map --------------------------------------------------------------

TEST(full_map_of_producers_nobody_moves_nobody_breeds) {
  ClassicWorld world = MakeWorld(4);
  world.PopulateRandom(1920, 0);
  CHECK_EQ(world.TotalCount(), 1920);
  CHECK_EQ(CountEmptyCells(world), 0);
  std::map<int, std::pair<int, int>> home;
  for (const auto& entry : world.creatures())
    home[entry.first] = {entry.second.row, entry.second.col};

  for (int turn = 1; turn <= 6; ++turn) {
    const TurnStats stats = world.Step();
    CHECK_EQ(stats.producers, 1920);
    CHECK_EQ(stats.producers_born, 0);
    // Timers reach 4 in turn 4, so every producer tries (and fails) from then on.
    CHECK_EQ(stats.producer_breed_failed, turn >= 4 ? 1920 : 0);
    for (const auto& entry : world.creatures()) {
      CHECK(home[entry.first] ==
            std::make_pair(entry.second.row, entry.second.col));  // never moved
      CHECK_EQ(entry.second.breed_timer, turn);  // kept, not reset
    }
  }
}

// 1920 consumers and nothing to eat: nobody can move (no empty cell, no
// producer). Everybody has hunger 3 after turn 3 and everybody dies in turn 4,
// including consumers that could move into cells freed earlier in turn 4:
// their hunger is also already 3.
TEST(full_map_of_consumers_all_alive_after_turn_3_all_dead_in_turn_4) {
  ClassicWorld world = MakeWorld(8);
  world.PopulateRandom(0, 1920);
  std::map<int, std::pair<int, int>> home;
  for (const auto& entry : world.creatures())
    home[entry.first] = {entry.second.row, entry.second.col};
  for (int turn = 1; turn <= 3; ++turn) {
    const TurnStats stats = world.Step();
    CHECK_EQ(stats.consumers, 1920);
    CHECK_EQ(stats.consumers_starved, 0);
    for (const auto& entry : world.creatures()) {
      CHECK(home[entry.first] ==
            std::make_pair(entry.second.row, entry.second.col));
      CHECK_EQ(entry.second.hunger, turn);
    }
  }
  const TurnStats fourth = world.Step();
  CHECK_EQ(fourth.consumers_starved, 1920);
  CHECK_EQ(fourth.consumers, 0);
  CHECK(world.IsExtinct());
  CHECK_EQ(CountEmptyCells(world), kCells);
}

TEST(populate_random_places_exact_counts_on_distinct_cells) {
  for (std::uint32_t seed = 1; seed <= 10; ++seed) {
    ClassicWorld world = MakeWorld(seed);
    world.PopulateRandom(100, 50);
    CHECK_EQ(world.Count(Kind::kProducer), 100);
    CHECK_EQ(world.Count(Kind::kConsumer), 50);
    CHECK_EQ(CountEmptyCells(world), kCells - 150);
    CheckConsistent(world);
    // IDs are unique and start at 1.
    CHECK_EQ(world.creatures().begin()->first, 1);
    CHECK_EQ(world.creatures().rbegin()->first, 150);
  }
}

TEST(populate_random_rejects_bad_counts) {
  ClassicWorld world = MakeWorld(1);
  CHECK_THROWS(world.PopulateRandom(-1, 0));
  CHECK_THROWS(world.PopulateRandom(0, -1));
  CHECK_THROWS(world.PopulateRandom(1000, 921));  // 1921 > 1920
  CHECK_THROWS(world.PopulateRandom(1921, 0));
  CHECK_EQ(world.TotalCount(), 0);  // nothing was placed by the failed calls
  world.PopulateRandom(1000, 920);  // exactly 1920 is fine
  CHECK_EQ(world.TotalCount(), 1920);
  CHECK_THROWS(world.PopulateRandom(1, 0));  // no empty cell left
}

TEST(placing_on_bad_or_occupied_cells_is_refused) {
  ClassicWorld world = MakeWorld(1);
  CHECK(world.PlaceCreature(Kind::kProducer, 3, 3) != 0);
  CHECK_EQ(world.PlaceCreature(Kind::kConsumer, 3, 3), 0);   // occupied
  CHECK_EQ(world.PlaceCreature(Kind::kProducer, -1, 0), 0);  // off the map
  CHECK_EQ(world.PlaceCreature(Kind::kProducer, 0, -1), 0);
  CHECK_EQ(world.PlaceCreature(Kind::kProducer, kRows, 0), 0);
  CHECK_EQ(world.PlaceCreature(Kind::kProducer, 0, kCols), 0);
  CHECK_EQ(world.TotalCount(), 1);
  CHECK(!world.RemoveCreature(999));
  CHECK(world.RemoveCreature(1));
  CHECK_EQ(world.TotalCount(), 0);
  CHECK_EQ(world.CellAt(3, 3), 0);
}

// ---- several creatures competing for one cell -------------------------------

// 1919 consumers and ONE empty cell. Up to eight consumers could reach that
// cell, but only one can take it; the cell it leaves may then be taken by
// another, and so on. Whatever the order, afterwards: still exactly one empty
// cell, 1919 creatures, nobody on two cells, and nobody acted twice
// (age 1) or moved more than one step.
TEST(many_consumers_competing_for_one_hole) {
  for (std::uint32_t seed = 1; seed <= 25; ++seed) {
    ClassicWorld world = MakeWorld(seed);
    for (int r = 0; r < kRows; ++r)
      for (int c = 0; c < kCols; ++c)
        if (!(r == 12 && c == 40)) world.PlaceCreature(Kind::kConsumer, r, c);
    const Before before = TakeBefore(world, 0);
    const TurnStats stats = world.Step();
    CheckTurn(before, world, stats);
    CHECK_EQ(world.TotalCount(), kCells - 1);
    CHECK_EQ(CountEmptyCells(world), 1);
    for (const auto& entry : world.creatures()) {
      CHECK_EQ(entry.second.age, 1);
      CHECK_EQ(entry.second.hunger, 1);  // nothing to eat
    }
  }
}

TEST(many_producers_competing_for_one_hole) {
  for (std::uint32_t seed = 1; seed <= 25; ++seed) {
    ClassicWorld world = MakeWorld(seed);
    for (int r = 0; r < kRows; ++r)
      for (int c = 0; c < kCols; ++c)
        if (!(r == 0 && c == 0)) world.PlaceCreature(Kind::kProducer, r, c);
    const Before before = TakeBefore(world, 0);
    const TurnStats stats = world.Step();
    CheckTurn(before, world, stats);
    CHECK_EQ(world.TotalCount(), kCells - 1);
    CHECK_EQ(CountEmptyCells(world), 1);
    CHECK_EQ(stats.producers_born, 0);
  }
}

// ---- breeding without space -----------------------------------------------

// The placement function itself (the only place where breeding can fail).
TEST(try_place_child_fails_when_all_neighbours_are_occupied) {
  const std::pair<int, int> spots[] = {{12, 40}, {0, 0}, {0, 40}, {23, 79}};
  for (const Kind kind : {Kind::kProducer, Kind::kConsumer}) {
    for (const auto& spot : spots) {
      ClassicWorld world = MakeWorld(1);
      world.PlaceCreature(Kind::kProducer, spot.first, spot.second);
      for (const Cell& cell : Neighbors(spot.first, spot.second))
        world.PlaceCreature(Kind::kConsumer, cell.row, cell.col);
      const int total = world.TotalCount();
      CHECK_EQ(world.TryPlaceChild(kind, spot.first, spot.second), 0);
      CHECK_EQ(world.TotalCount(), total);  // nothing was added
    }
  }
}

TEST(try_place_child_uses_the_only_empty_neighbour) {
  for (std::uint32_t seed = 1; seed <= 20; ++seed) {
    ClassicWorld world = MakeWorld(seed);
    const int parent_row = 12, parent_col = 40;
    world.PlaceCreature(Kind::kProducer, parent_row, parent_col);
    const std::vector<Cell> around = Neighbors(parent_row, parent_col);
    // Leave exactly the last neighbour empty.
    for (std::size_t i = 0; i + 1 < around.size(); ++i)
      world.PlaceCreature(Kind::kConsumer, around[i].row, around[i].col);
    const int id = world.TryPlaceChild(Kind::kConsumer, parent_row, parent_col);
    REQUIRE(id != 0);
    CHECK_EQ(world.Find(id)->row, around.back().row);
    CHECK_EQ(world.Find(id)->col, around.back().col);
    CHECK(world.Find(id)->kind == Kind::kConsumer);
    // Now it is full: the next attempt fails.
    CHECK_EQ(world.TryPlaceChild(Kind::kConsumer, parent_row, parent_col), 0);
  }
}

TEST(try_place_child_picks_uniformly_among_empty_neighbours) {
  // Parent in the middle, 3 of its 8 neighbours (directions 1, 4, 6) empty.
  const int seeds = 3000;
  std::map<std::pair<int, int>, int> landed;
  for (int s = 1; s <= seeds; ++s) {
    ClassicWorld world = MakeWorld(static_cast<std::uint32_t>(s));
    world.PlaceCreature(Kind::kProducer, 12, 40);
    const std::vector<Cell> around = Neighbors(12, 40);
    for (std::size_t i = 0; i < around.size(); ++i) {
      if (i == 1 || i == 4 || i == 6) continue;  // keep these three empty
      world.PlaceCreature(Kind::kConsumer, around[i].row, around[i].col);
    }
    const int id = world.TryPlaceChild(Kind::kProducer, 12, 40);
    REQUIRE(id != 0);
    ++landed[{world.Find(id)->row, world.Find(id)->col}];
  }
  CHECK_EQ(landed.size(), std::size_t{3});
  for (const auto& entry : landed) {
    CHECK(entry.second > 800 && entry.second < 1200);  // about 1000 each
  }
}

// A producer that is completely surrounded cannot move; at timer 4 its
// breeding fails and the timer is KEPT (not reset), so it tries again every
// following turn. When room appears, it breeds on the very next turn.
TEST(surrounded_producer_fails_keeps_timer_and_breeds_when_room_appears) {
  ClassicWorld world = MakeWorld(6);
  world.PopulateRandom(1920, 0);
  const int target = 777;
  const Creature start = *world.Find(target);

  for (int turn = 1; turn <= 5; ++turn) {
    const TurnStats stats = world.Step();
    REQUIRE(world.Find(target) != nullptr);
    CHECK_EQ(world.Find(target)->row, start.row);       // could not move
    CHECK_EQ(world.Find(target)->col, start.col);
    CHECK_EQ(world.Find(target)->breed_timer, turn);    // 4 stays 4+, no reset
    CHECK_EQ(stats.producers_born, 0);
  }
  // Make room: remove everybody else. Turn 6: the producer (timer 6 >= 4) can
  // move now, and the cell it leaves lets it breed immediately.
  RemoveAllExcept(world, target);
  const TurnStats sixth = world.Step();
  CHECK_EQ(sixth.producers_born, 1);
  CHECK_EQ(world.Count(Kind::kProducer), 2);
  CHECK_EQ(world.Find(target)->breed_timer, 0);  // reset after success
}

// A producer in a corner whose 3 neighbours are all occupied by consumers
// (consumers do not move in the producer phase) is boxed in, so it can neither
// move nor breed.
TEST(producer_boxed_in_a_corner_can_neither_move_nor_breed) {
  ClassicWorld world = MakeWorld(3);
  const int producer = world.PlaceCreature(Kind::kProducer, 0, 0);
  world.SetCounters(producer, 3, 3, 0);  // its next turn is its 4th
  world.PlaceCreature(Kind::kConsumer, 0, 1);
  world.PlaceCreature(Kind::kConsumer, 1, 0);
  world.PlaceCreature(Kind::kConsumer, 1, 1);
  const TurnStats stats = world.Step();
  // Producer phase: stuck, breeding fails. (The consumers then eat it, since
  // it is the only thing they can reach; that is the consumer phase.)
  CHECK_EQ(stats.producer_breed_failed, 1);
  CHECK_EQ(stats.producers_born, 0);
  CHECK_EQ(stats.breed_failed_after_move, 0);
}
