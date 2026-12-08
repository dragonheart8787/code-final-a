#include "classic/classic_world.hpp"

#include <cstddef>
#include <stdexcept>
#include <vector>

#include "core/hash.hpp"

namespace ecosim {

ClassicWorld::ClassicWorld(const ClassicConfig& config, std::uint32_t seed)
    : config_(config), rng_(seed) {}

// ---------------------------------------------------------------------------
// Setting up
// ---------------------------------------------------------------------------

int ClassicWorld::PlaceCreature(Kind kind, int row, int col) {
  if (!InBounds(row, col) || Slot(row, col) != 0) {
    return 0;
  }
  Creature creature;
  creature.id = next_id_++;
  creature.kind = kind;
  creature.row = row;
  creature.col = col;
  creatures_[creature.id] = creature;
  Slot(row, col) = creature.id;
  return creature.id;
}

bool ClassicWorld::RemoveCreature(int id) {
  const auto it = creatures_.find(id);
  if (it == creatures_.end()) {
    return false;
  }
  Slot(it->second.row, it->second.col) = 0;
  creatures_.erase(it);
  return true;
}

bool ClassicWorld::SetCounters(int id, int age, int breed_timer, int hunger) {
  const auto it = creatures_.find(id);
  if (it == creatures_.end()) {
    return false;
  }
  it->second.age = age;
  it->second.breed_timer = breed_timer;
  it->second.hunger = hunger;
  return true;
}

void ClassicWorld::PopulateRandom(int producers, int consumers) {
  if (producers < 0 || consumers < 0) {
    throw std::invalid_argument("creature counts must not be negative");
  }
  // List every empty cell in row-major order, shuffle, take the first ones.
  std::vector<Cell> empty_cells;
  for (int r = 0; r < kRows; ++r) {
    for (int c = 0; c < kCols; ++c) {
      if (Slot(r, c) == 0) {
        empty_cells.push_back({r, c});
      }
    }
  }
  const std::size_t wanted =
      static_cast<std::size_t>(producers) + static_cast<std::size_t>(consumers);
  if (wanted > empty_cells.size()) {
    throw std::invalid_argument("not enough empty cells");
  }
  rng_.Shuffle(empty_cells);
  std::size_t next = 0;
  for (int i = 0; i < producers; ++i, ++next) {
    PlaceCreature(Kind::kProducer, empty_cells[next].row, empty_cells[next].col);
  }
  for (int i = 0; i < consumers; ++i, ++next) {
    PlaceCreature(Kind::kConsumer, empty_cells[next].row, empty_cells[next].col);
  }
}

int ClassicWorld::TryPlaceChild(Kind kind, int parent_row, int parent_col) {
  std::vector<Cell> empty_neighbors;
  for (const Cell& cell : Neighbors(parent_row, parent_col)) {
    if (Slot(cell.row, cell.col) == 0) {
      empty_neighbors.push_back(cell);
    }
  }
  if (empty_neighbors.empty()) {
    return 0;  // no room: breeding fails
  }
  const Cell chosen =
      empty_neighbors[rng_.Below(static_cast<std::uint32_t>(empty_neighbors.size()))];
  return PlaceCreature(kind, chosen.row, chosen.col);
}

// ---------------------------------------------------------------------------
// One turn
// ---------------------------------------------------------------------------

TurnStats ClassicWorld::Step() {
  ++turn_;
  TurnStats stats;
  stats.turn = turn_;

  // ID snapshot at the start of the turn. std::map is ordered by ID, so the
  // lists start in a fixed order before they are shuffled.
  std::vector<int> producer_ids;
  std::vector<int> consumer_ids;
  for (const auto& entry : creatures_) {
    if (entry.second.kind == Kind::kProducer) {
      producer_ids.push_back(entry.first);
    } else {
      consumer_ids.push_back(entry.first);
    }
  }

  // Producers first. A creature removed earlier in the phase is skipped.
  rng_.Shuffle(producer_ids);
  for (int id : producer_ids) {
    if (creatures_.count(id) != 0) {
      ActProducer(id, stats);
    }
  }

  // Then consumers.
  rng_.Shuffle(consumer_ids);
  for (int id : consumer_ids) {
    if (creatures_.count(id) != 0) {
      ActConsumer(id, stats);
    }
  }

  stats.producers = Count(Kind::kProducer);
  stats.consumers = Count(Kind::kConsumer);
  return stats;
}

void ClassicWorld::MoveCreature(Creature& creature, Cell to) {
  Slot(creature.row, creature.col) = 0;
  creature.row = to.row;
  creature.col = to.col;
  Slot(to.row, to.col) = creature.id;
}

void ClassicWorld::ActProducer(int id, TurnStats& stats) {
  Creature& self = creatures_.at(id);
  ++self.age;
  ++self.breed_timer;

  // Move to a uniformly random empty neighbour, if there is one.
  std::vector<Cell> empty_neighbors;
  for (const Cell& cell : Neighbors(self.row, self.col)) {
    if (Slot(cell.row, cell.col) == 0) {
      empty_neighbors.push_back(cell);
    }
  }
  bool moved = false;
  if (!empty_neighbors.empty()) {
    MoveCreature(self, empty_neighbors[rng_.Below(
                           static_cast<std::uint32_t>(empty_neighbors.size()))]);
    moved = true;
  }

  // Breed when the timer is ready. Success resets it; failure keeps it, so
  // the producer tries again next turn.
  if (self.breed_timer >= config_.breed_period) {
    if (TryPlaceChild(Kind::kProducer, self.row, self.col) != 0) {
      self.breed_timer = 0;
      ++stats.producers_born;
    } else {
      ++stats.producer_breed_failed;
      if (moved) {
        ++stats.breed_failed_after_move;
      }
    }
  }
}

void ClassicWorld::ActConsumer(int id, TurnStats& stats) {
  Creature& self = creatures_.at(id);
  ++self.age;

  // Options: neighbouring cells that are empty or hold a producer.
  std::vector<Cell> options;
  for (const Cell& cell : Neighbors(self.row, self.col)) {
    const int occupant = Slot(cell.row, cell.col);
    if (occupant == 0 || creatures_.at(occupant).kind == Kind::kProducer) {
      options.push_back(cell);
    }
  }

  bool moved = false;
  bool ate = false;
  if (!options.empty()) {
    const Cell target =
        options[rng_.Below(static_cast<std::uint32_t>(options.size()))];
    const int occupant = Slot(target.row, target.col);
    if (occupant != 0) {
      RemoveCreature(occupant);  // the producer is eaten
      ++stats.producers_eaten;
      ate = true;
    }
    MoveCreature(self, target);
    moved = true;
  }

  if (ate) {
    self.hunger = 0;
    if (TryPlaceChild(Kind::kConsumer, self.row, self.col) != 0) {
      ++stats.consumers_born;
    } else {
      ++stats.consumer_breed_failed;
      if (moved) {
        ++stats.breed_failed_after_move;
      }
    }
  } else {
    ++self.hunger;
    if (self.hunger >= config_.hunger_limit) {
      RemoveCreature(id);  // starved; `self` must not be used after this
      ++stats.consumers_starved;
    }
  }
}

// ---------------------------------------------------------------------------
// Reading
// ---------------------------------------------------------------------------

const Creature* ClassicWorld::Find(int id) const {
  const auto it = creatures_.find(id);
  return it == creatures_.end() ? nullptr : &it->second;
}

int ClassicWorld::Count(Kind kind) const {
  int count = 0;
  for (const auto& entry : creatures_) {
    if (entry.second.kind == kind) {
      ++count;
    }
  }
  return count;
}

std::uint64_t ClassicWorld::StateHash() const {
  Fnv1a64 hash;
  hash.AddU32(static_cast<std::uint32_t>(turn_));
  hash.AddU32(static_cast<std::uint32_t>(next_id_));
  hash.AddU32(static_cast<std::uint32_t>(creatures_.size()));
  for (const auto& entry : creatures_) {  // ordered by ID
    const Creature& c = entry.second;
    hash.AddU32(static_cast<std::uint32_t>(c.id));
    hash.AddU32(static_cast<std::uint32_t>(c.kind));
    hash.AddU32(static_cast<std::uint32_t>(c.row));
    hash.AddU32(static_cast<std::uint32_t>(c.col));
    hash.AddU32(static_cast<std::uint32_t>(c.age));
    hash.AddU32(static_cast<std::uint32_t>(c.breed_timer));
    hash.AddU32(static_cast<std::uint32_t>(c.hunger));
  }
  return hash.value();
}

}  // namespace ecosim
