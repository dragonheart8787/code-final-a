#include "cli/cli_input.hpp"

#include <istream>
#include <ostream>
#include <string>

namespace ecosim {

namespace {

bool IsSpace(char c) {
  return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

bool IsDigit(char c) { return c >= '0' && c <= '9'; }

}  // namespace

ParseResult ParseUnsigned(const std::string& text, std::uint64_t max_value) {
  ParseResult result;

  // Trim whitespace at both ends (also removes the '\r' of Windows line ends).
  std::size_t begin = 0;
  std::size_t end = text.size();
  while (begin < end && IsSpace(text[begin])) ++begin;
  while (end > begin && IsSpace(text[end - 1])) --end;
  if (begin == end) {
    result.status = ParseStatus::kEmpty;
    return result;
  }

  // A leading '-' followed only by digits is a negative number.
  bool negative = false;
  if (text[begin] == '-') {
    negative = true;
    ++begin;
    if (begin == end) {
      result.status = ParseStatus::kNotANumber;  // just "-"
      return result;
    }
  }

  // Everything left must be a digit. This rejects trailing junk like "12abc".
  for (std::size_t i = begin; i < end; ++i) {
    if (!IsDigit(text[i])) {
      result.status = ParseStatus::kNotANumber;
      return result;
    }
  }
  if (negative) {
    result.status = ParseStatus::kNegative;
    return result;
  }

  // Build the value digit by digit, checking BEFORE each step that
  // value * 10 + digit would still be <= max_value (so nothing can overflow).
  std::uint64_t value = 0;
  for (std::size_t i = begin; i < end; ++i) {
    const std::uint64_t digit = static_cast<std::uint64_t>(text[i] - '0');
    if (value > max_value / 10 ||
        (value == max_value / 10 && digit > max_value % 10)) {
      result.status = ParseStatus::kOutOfRange;
      return result;
    }
    value = value * 10 + digit;
  }
  result.status = ParseStatus::kOk;
  result.value = value;
  return result;
}

const char* DescribeStatus(ParseStatus status) {
  switch (status) {
    case ParseStatus::kOk:
      return "ok";
    case ParseStatus::kEmpty:
      return "empty input";
    case ParseStatus::kNotANumber:
      return "not a plain whole number";
    case ParseStatus::kNegative:
      return "negative numbers are not allowed";
    case ParseStatus::kOutOfRange:
      return "number is too large";
  }
  return "unknown error";
}

bool PromptUnsigned(std::istream& in, std::ostream& out,
                    const std::string& prompt, std::uint64_t max_value,
                    int max_attempts, std::uint64_t& result) {
  for (int attempt = 0; attempt < max_attempts; ++attempt) {
    out << prompt << " [0.." << max_value << "]: " << std::flush;
    std::string line;
    if (!std::getline(in, line)) {
      out << "\nERROR: end of input while waiting for a number\n";
      return false;
    }
    const ParseResult parsed = ParseUnsigned(line, max_value);
    if (parsed.status == ParseStatus::kOk) {
      result = parsed.value;
      return true;
    }
    out << "ERROR: " << DescribeStatus(parsed.status) << "\n";
  }
  out << "ERROR: too many invalid answers\n";
  return false;
}

}  // namespace ecosim
