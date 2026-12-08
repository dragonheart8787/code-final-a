// Plain data types for Classic Mode.
#pragma once

namespace ecosim {

// The two Classic rule numbers live here so they are easy to find and change.
// (Tests deliberately do NOT read these; they hard-code the teacher's 4.)
struct ClassicConfig {
  int breed_period = 4;  // producer tries to breed when its timer reaches this
  int hunger_limit = 4;  // consumer dies when its hunger reaches this
};

enum class Kind { kProducer = 1, kConsumer = 2 };

struct Creature {
  int id = 0;          // unique, starts at 1, never reused
  Kind kind = Kind::kProducer;
  int row = 0;
  int col = 0;
  int age = 0;         // number of turns this creature has acted
  int breed_timer = 0; // producers only: turns since last successful breeding
  int hunger = 0;      // consumers only: turns since last meal
};

// What happened during one call to ClassicWorld::Step().
struct TurnStats {
  int turn = 0;
  int producers = 0;  // population at the END of the turn
  int consumers = 0;
  int producers_born = 0;
  int consumers_born = 0;
  int producers_eaten = 0;
  int consumers_starved = 0;
  int producer_breed_failed = 0;
  int consumer_breed_failed = 0;
  // Diagnostic: breeding attempts that failed even though the creature had
  // just moved. The rules say this can never happen (the cell it left is
  // empty); tests check that it stays 0.
  int breed_failed_after_move = 0;
};

}  // namespace ecosim
