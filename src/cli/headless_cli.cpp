#include "cli/headless_cli.hpp"

#include <cstdint>
#include <iomanip>
#include <iostream>
#include <optional>
#include <sstream>

#include "classic/classic_world.hpp"
#include "cli/cli_input.hpp"
#include "core/constants.hpp"

namespace ecosim {

namespace {

constexpr int kExitOk = 0;
constexpr int kExitBadInput = 2;
constexpr int kMaxPromptAttempts = 3;
constexpr std::uint64_t kMaxTurns = 1000000;
constexpr std::uint64_t kMaxSeed = 4294967295ULL;
constexpr std::uint64_t kDefaultTurns = 100;
constexpr std::uint64_t kDefaultSeed = 1;

void PrintUsage(std::ostream& out) {
  out << "Usage: ecosim_headless [--producers N] [--consumers N]"
         " [--turns N] [--seed N]\n"
         "  --producers N  initial producers (asked on stdin if missing)\n"
         "  --consumers N  initial consumers (asked on stdin if missing)\n"
         "                 producers + consumers must be <= "
      << kCells << "\n"
      << "  --turns N      number of turns, 0.." << kMaxTurns << " (default "
      << kDefaultTurns << ")\n"
      << "  --seed N       random seed, 0.." << kMaxSeed << " (default "
      << kDefaultSeed << ")\n"
      << "Exit code 0 = ok, 2 = invalid input.\n";
}

std::string Hex64(std::uint64_t value) {
  std::ostringstream text;
  text << std::hex << std::setw(16) << std::setfill('0') << value;
  return text.str();
}

void PrintRow(std::ostream& out, int turn, int producers, int consumers,
              const TurnStats* stats, std::uint64_t hash) {
  out << std::setw(6) << turn << std::setw(10) << producers << std::setw(10)
      << consumers << std::setw(8) << (stats ? stats->producers_born : 0)
      << std::setw(8) << (stats ? stats->consumers_born : 0) << std::setw(8)
      << (stats ? stats->producers_eaten : 0) << std::setw(8)
      << (stats ? stats->consumers_starved : 0) << "  " << Hex64(hash) << "\n";
}

}  // namespace

int RunHeadless(const std::vector<std::string>& args, std::istream& in,
                std::ostream& out, std::ostream& err) {
  std::optional<std::uint64_t> producers;
  std::optional<std::uint64_t> consumers;
  std::uint64_t turns = kDefaultTurns;
  std::uint64_t seed = kDefaultSeed;

  // --- Read options (every problem ends the program with exit code 2) -----
  for (std::size_t i = 0; i < args.size(); ++i) {
    const std::string& name = args[i];
    if (name == "--help" || name == "-h") {
      PrintUsage(out);
      return kExitOk;
    }
    const bool known = name == "--producers" || name == "--consumers" ||
                       name == "--turns" || name == "--seed";
    if (!known) {
      err << "ERROR: unknown option '" << name << "'\n";
      PrintUsage(err);
      return kExitBadInput;
    }
    if (i + 1 >= args.size()) {
      err << "ERROR: option " << name << " needs a value\n";
      return kExitBadInput;
    }
    const std::string& text = args[++i];
    const std::uint64_t max_value =
        (name == "--turns") ? kMaxTurns
        : (name == "--seed") ? kMaxSeed
                             : static_cast<std::uint64_t>(kCells);
    const ParseResult parsed = ParseUnsigned(text, max_value);
    if (parsed.status != ParseStatus::kOk) {
      err << "ERROR: " << name << ": " << DescribeStatus(parsed.status)
          << " (allowed 0.." << max_value << ")\n";
      return kExitBadInput;
    }
    if (name == "--producers") producers = parsed.value;
    if (name == "--consumers") consumers = parsed.value;
    if (name == "--turns") turns = parsed.value;
    if (name == "--seed") seed = parsed.value;
  }

  // --- Ask for anything still missing --------------------------------------
  std::uint64_t value = 0;
  if (!producers) {
    if (!PromptUnsigned(in, out, "Initial producers", kCells,
                        kMaxPromptAttempts, value)) {
      err << "ERROR: no valid number of producers\n";
      return kExitBadInput;
    }
    producers = value;
  }
  if (!consumers) {
    if (!PromptUnsigned(in, out, "Initial consumers", kCells,
                        kMaxPromptAttempts, value)) {
      err << "ERROR: no valid number of consumers\n";
      return kExitBadInput;
    }
    consumers = value;
  }

  if (*producers + *consumers > static_cast<std::uint64_t>(kCells)) {
    err << "ERROR: producers + consumers = " << (*producers + *consumers)
        << " exceeds the " << kCells << " cells of the map\n";
    return kExitBadInput;
  }

  // --- Run -----------------------------------------------------------------
  ClassicWorld world(ClassicConfig{}, static_cast<std::uint32_t>(seed));
  world.PopulateRandom(static_cast<int>(*producers),
                       static_cast<int>(*consumers));

  out << "EcoSim Classic (headless): producers=" << *producers
      << " consumers=" << *consumers << " turns=" << turns << " seed=" << seed
      << "\n";
  out << "  turn producers consumers  born_p  born_c   eaten starved  state_hash\n";
  PrintRow(out, 0, world.Count(Kind::kProducer), world.Count(Kind::kConsumer),
           nullptr, world.StateHash());

  if (world.IsExtinct()) {
    out << "Result: no creatures at start (turn 0); nothing to simulate.\n";
    return kExitOk;
  }

  for (std::uint64_t t = 1; t <= turns; ++t) {
    const TurnStats stats = world.Step();
    PrintRow(out, stats.turn, stats.producers, stats.consumers, &stats,
             world.StateHash());
    if (world.IsExtinct()) {
      out << "Result: all creatures extinct at turn " << stats.turn << ".\n";
      return kExitOk;
    }
  }
  out << "Result: finished turn " << world.turn() << " with "
      << world.Count(Kind::kProducer) << " producers and "
      << world.Count(Kind::kConsumer) << " consumers.\n";
  return kExitOk;
}

}  // namespace ecosim
