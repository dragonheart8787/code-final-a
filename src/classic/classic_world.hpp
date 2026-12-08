// Classic Mode: the teacher's original rules, and nothing else.
// This module does not know about curses, files or the terminal.
//
// Turn order (see docs/ASSUMPTIONS.md):
//   1. take an ID snapshot of all producers and all consumers
//   2. shuffle producers, each live one acts (move, then try to breed)
//   3. shuffle consumers, each live one acts (move/eat, then breed or starve)
// Creatures born during the turn are not in the snapshot, so they first act
// on the next turn.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>

#include "classic/classic_types.hpp"
#include "core/constants.hpp"
#include "core/direction.hpp"
#include "core/rng.hpp"

namespace ecosim {

class ClassicWorld {
 public:
  ClassicWorld(const ClassicConfig& config, std::uint32_t seed);

  // --- Setting up a world -------------------------------------------------
  // Put one creature on an empty in-bounds cell. Returns its new ID,
  // or 0 if the cell is out of bounds or occupied.
  int PlaceCreature(Kind kind, int row, int col);

  // Remove a creature. Returns false if the ID does not exist.
  bool RemoveCreature(int id);

  // Overwrite a creature's counters (used by tests and, later, by loading).
  bool SetCounters(int id, int age, int breed_timer, int hunger);

  // Place producers + consumers on distinct random empty cells.
  // Throws std::invalid_argument if a count is negative or there is not
  // enough empty space.
  void PopulateRandom(int producers, int consumers);

  // Try to put a newborn on a random empty cell next to (parent_row,
  // parent_col). Returns the new ID, or 0 if no neighbour is empty.
  // This is the one place where "breeding fails for lack of space" happens.
  int TryPlaceChild(Kind kind, int parent_row, int parent_col);

  // --- Running ------------------------------------------------------------
  TurnStats Step();

  // --- Reading the state --------------------------------------------------
  int turn() const { return turn_; }
  int CellAt(int row, int col) const { return Slot(row, col); }  // ID or 0
  const Creature* Find(int id) const;
  const std::map<int, Creature>& creatures() const { return creatures_; }
  int Count(Kind kind) const;
  int TotalCount() const { return static_cast<int>(creatures_.size()); }
  bool IsExtinct() const { return creatures_.empty(); }

  // Hash of everything that defines the world (turn, IDs, kinds, positions,
  // counters). Same seed + same inputs must give the same hash everywhere.
  std::uint64_t StateHash() const;

 private:
  void ActProducer(int id, TurnStats& stats);
  void ActConsumer(int id, TurnStats& stats);
  void MoveCreature(Creature& creature, Cell to);

  // The map cell (row, col). Only place that converts int -> array index.
  int& Slot(int row, int col) {
    return grid_[static_cast<std::size_t>(row)][static_cast<std::size_t>(col)];
  }
  int Slot(int row, int col) const {
    return grid_[static_cast<std::size_t>(row)][static_cast<std::size_t>(col)];
  }

  ClassicConfig config_;
  Rng rng_;
  int turn_ = 0;
  int next_id_ = 1;
  // Map: grid_[row][col] holds a creature ID, or 0 for an empty cell.
  std::array<std::array<int, kCols>, kRows> grid_{};
  // Creature list, ordered by ID (std::map iterates in key order, so the
  // order is the same on every platform). Nodes never move, so a reference
  // to one creature stays valid while other creatures are added or removed.
  std::map<int, Creature> creatures_;
};

}  // namespace ecosim
