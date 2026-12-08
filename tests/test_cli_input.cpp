// Tests for input parsing and the headless CLI (SPEC 10: invalid, negative and
// non-numeric input; EOF must not loop forever).
#include <sstream>
#include <string>
#include <vector>

#include "cli/cli_input.hpp"
#include "cli/headless_cli.hpp"
#include "test_framework.hpp"

using ecosim::ParseResult;
using ecosim::ParseStatus;
using ecosim::ParseUnsigned;
using ecosim::PromptUnsigned;
using ecosim::RunHeadless;

namespace {

struct CliRun {
  int code = -1;
  std::string out;
  std::string err;
};

CliRun RunCli(const std::vector<std::string>& args, const std::string& input) {
  std::istringstream in(input);
  std::ostringstream out;
  std::ostringstream err;
  CliRun run;
  run.code = RunHeadless(args, in, out, err);
  run.out = out.str();
  run.err = err.str();
  return run;
}

bool Contains(const std::string& text, const std::string& part) {
  return text.find(part) != std::string::npos;
}

}  // namespace

TEST(parse_accepts_plain_numbers) {
  ParseResult r = ParseUnsigned("0", 1920);
  CHECK(r.status == ParseStatus::kOk);
  CHECK_EQ(r.value, 0u);
  r = ParseUnsigned("1920", 1920);
  CHECK(r.status == ParseStatus::kOk);
  CHECK_EQ(r.value, 1920u);
  r = ParseUnsigned("007", 1920);  // leading zeros are fine
  CHECK(r.status == ParseStatus::kOk);
  CHECK_EQ(r.value, 7u);
  r = ParseUnsigned("  42 \r\n", 1920);  // whitespace / Windows line end
  CHECK(r.status == ParseStatus::kOk);
  CHECK_EQ(r.value, 42u);
}

TEST(parse_rejects_empty) {
  CHECK(ParseUnsigned("", 10).status == ParseStatus::kEmpty);
  CHECK(ParseUnsigned("   \t", 10).status == ParseStatus::kEmpty);
}

TEST(parse_rejects_non_numbers_and_trailing_junk) {
  const char* bad[] = {"abc",  "12abc", "abc12", "1.5",  "1e3",  "+3",
                       "0x10", "1 2",   "--5",   "-",    "5-",   "٣",
                       "１２"  /* full-width digits */, "1,000", "NaN"};
  for (const char* text : bad) {
    const ParseResult r = ParseUnsigned(text, 1920);
    CHECK(r.status == ParseStatus::kNotANumber);
  }
  const std::string with_nul("12\0" "3", 4);  // embedded NUL character
  CHECK(ParseUnsigned(with_nul, 1920).status == ParseStatus::kNotANumber);
}

TEST(parse_rejects_negative_numbers) {
  CHECK(ParseUnsigned("-5", 1920).status == ParseStatus::kNegative);
  CHECK(ParseUnsigned("-0", 1920).status == ParseStatus::kNegative);
  CHECK(ParseUnsigned(" -100 ", 1920).status == ParseStatus::kNegative);
}

TEST(parse_rejects_out_of_range_and_overflow) {
  CHECK(ParseUnsigned("1921", 1920).status == ParseStatus::kOutOfRange);
  CHECK(ParseUnsigned("4294967296", 4294967295ULL).status ==
        ParseStatus::kOutOfRange);
  CHECK(ParseUnsigned("4294967295", 4294967295ULL).status == ParseStatus::kOk);
  // Larger than any 64-bit integer: must be rejected, not wrap around.
  CHECK(ParseUnsigned("99999999999999999999999999", 1920).status ==
        ParseStatus::kOutOfRange);
  CHECK(ParseUnsigned("18446744073709551616", UINT64_MAX).status ==
        ParseStatus::kOutOfRange);  // 2^64
  CHECK(ParseUnsigned("18446744073709551615", UINT64_MAX).status ==
        ParseStatus::kOk);  // 2^64 - 1
}

TEST(prompt_retries_then_succeeds) {
  std::istringstream in("abc\n-1\n5000\n12\n");
  std::ostringstream out;
  std::uint64_t value = 0;
  CHECK(PromptUnsigned(in, out, "N", 1920, 5, value));
  CHECK_EQ(value, 12u);
  CHECK(Contains(out.str(), "ERROR"));
}

TEST(prompt_gives_up_after_max_attempts) {
  // An endless stream of bad answers must still terminate.
  std::string many;
  for (int i = 0; i < 1000; ++i) many += "xyz\n";
  std::istringstream in(many);
  std::ostringstream out;
  std::uint64_t value = 0;
  CHECK(!PromptUnsigned(in, out, "N", 1920, 3, value));
  CHECK(Contains(out.str(), "too many invalid answers"));
}

TEST(prompt_stops_at_end_of_input) {
  std::uint64_t value = 0;
  {
    std::istringstream in("");  // EOF immediately
    std::ostringstream out;
    CHECK(!PromptUnsigned(in, out, "N", 1920, 3, value));
    CHECK(Contains(out.str(), "end of input"));
  }
  {
    std::istringstream in("abc\n");  // one bad answer, then EOF
    std::ostringstream out;
    CHECK(!PromptUnsigned(in, out, "N", 1920, 3, value));
    CHECK(Contains(out.str(), "end of input"));
  }
  {
    std::istringstream in("12");  // last line without a newline still counts
    std::ostringstream out;
    CHECK(PromptUnsigned(in, out, "N", 1920, 3, value));
    CHECK_EQ(value, 12u);
  }
}

TEST(cli_runs_with_valid_arguments) {
  const CliRun run = RunCli({"--producers", "50", "--consumers", "10",
                             "--turns", "5", "--seed", "3"}, "");
  CHECK_EQ(run.code, 0);
  CHECK(Contains(run.out, "Result: finished turn 5"));
  CHECK(run.err.empty());
}

TEST(cli_reads_missing_numbers_from_stdin) {
  const CliRun run = RunCli({"--turns", "2"}, "20\n5\n");
  CHECK_EQ(run.code, 0);
  CHECK(Contains(run.out, "producers=20 consumers=5"));
}

TEST(cli_same_arguments_give_identical_output) {
  const std::vector<std::string> args = {"--producers", "100", "--consumers",
                                         "30", "--turns", "40", "--seed", "9"};
  const CliRun a = RunCli(args, "");
  const CliRun b = RunCli(args, "");
  CHECK_EQ(a.code, 0);
  CHECK_EQ(a.out, b.out);
}

TEST(cli_rejects_bad_numbers) {
  const std::vector<std::vector<std::string>> bad_args = {
      {"--producers", "abc"},
      {"--producers", "-1"},
      {"--producers", "12abc"},
      {"--producers", "1921"},
      {"--producers", "99999999999999999999"},
      {"--consumers", "-5"},
      {"--producers", "10", "--consumers", "1.5"},
      {"--producers", "10", "--consumers", "10", "--turns", "-1"},
      {"--producers", "10", "--consumers", "10", "--turns", "1000001"},
      {"--producers", "10", "--consumers", "10", "--seed", "4294967296"},
      {"--producers", "10", "--consumers", "10", "--seed", "x"},
      {"--producers", ""},
  };
  for (const auto& args : bad_args) {
    const CliRun run = RunCli(args, "");
    CHECK_EQ(run.code, 2);
    CHECK(Contains(run.err, "ERROR"));
    CHECK(!Contains(run.out, "Result:"));  // never started a simulation
  }
}

TEST(cli_rejects_total_over_1920) {
  CliRun run = RunCli({"--producers", "1000", "--consumers", "921"}, "");
  CHECK_EQ(run.code, 2);
  CHECK(Contains(run.err, "exceeds"));
  run = RunCli({"--producers", "1920", "--consumers", "1"}, "");
  CHECK_EQ(run.code, 2);
  // Exactly 1920 is allowed.
  run = RunCli({"--producers", "1000", "--consumers", "920", "--turns", "1"}, "");
  CHECK_EQ(run.code, 0);
}

TEST(cli_rejects_bad_usage) {
  CliRun run = RunCli({"--bogus"}, "");
  CHECK_EQ(run.code, 2);
  run = RunCli({"--producers"}, "");  // missing value
  CHECK_EQ(run.code, 2);
  run = RunCli({"10"}, "");  // stray argument
  CHECK_EQ(run.code, 2);
}

TEST(cli_stdin_garbage_and_eof_terminate_with_error) {
  // EOF at the first prompt.
  CliRun run = RunCli({}, "");
  CHECK_EQ(run.code, 2);
  CHECK(Contains(run.err, "ERROR"));
  // Endless garbage must stop after the attempt limit.
  std::string garbage;
  for (int i = 0; i < 1000; ++i) garbage += "-7\n";
  run = RunCli({}, garbage);
  CHECK_EQ(run.code, 2);
  // Valid producers, then EOF while waiting for consumers.
  run = RunCli({}, "10\n");
  CHECK_EQ(run.code, 2);
}

TEST(cli_empty_map_is_handled) {
  const CliRun run = RunCli({"--producers", "0", "--consumers", "0"}, "");
  CHECK_EQ(run.code, 0);
  CHECK(Contains(run.out, "no creatures at start"));
}

TEST(cli_reports_extinction) {
  // A single consumer with no food starves at turn 4 (SPEC 3.4).
  const CliRun run = RunCli({"--producers", "0", "--consumers", "1",
                             "--turns", "50"}, "");
  CHECK_EQ(run.code, 0);
  CHECK(Contains(run.out, "all creatures extinct at turn 4"));
}

TEST(cli_help_exits_zero) {
  const CliRun run = RunCli({"--help"}, "");
  CHECK_EQ(run.code, 0);
  CHECK(Contains(run.out, "Usage"));
}
