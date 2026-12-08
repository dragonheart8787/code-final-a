// Strict parsing of user input for the headless CLI.
// Accepts only plain decimal digits (surrounding whitespace is ignored).
// Everything else is rejected with a clear reason, and prompting always ends:
// at end of input, or after a fixed number of bad attempts.
#pragma once

#include <cstdint>
#include <iosfwd>
#include <string>

namespace ecosim {

enum class ParseStatus {
  kOk,
  kEmpty,        // nothing but whitespace
  kNotANumber,   // letters, symbols, "12abc", "1.5", "+3", "1 2", ...
  kNegative,     // "-5"
  kOutOfRange,   // too big (this also covers integer overflow)
};

struct ParseResult {
  ParseStatus status = ParseStatus::kEmpty;
  std::uint64_t value = 0;  // valid only when status == kOk
};

// Parse text as an unsigned integer in [0, max_value].
ParseResult ParseUnsigned(const std::string& text, std::uint64_t max_value);

// Short English description of a failed status, e.g. "not a number".
const char* DescribeStatus(ParseStatus status);

// Ask for one number on `out`, read it from `in`. Returns true and sets
// `result` on success. Returns false (after printing a reason) at end of
// input, or after `max_attempts` invalid answers.
bool PromptUnsigned(std::istream& in, std::ostream& out,
                    const std::string& prompt, std::uint64_t max_value,
                    int max_attempts, std::uint64_t& result);

}  // namespace ecosim
