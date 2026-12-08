// Headless (no curses) command line front end for Classic Mode.
#pragma once

#include <iosfwd>
#include <string>
#include <vector>

namespace ecosim {

// Runs the CLI. `args` excludes the program name.
// Returns the process exit code: 0 = ok, 2 = bad input or usage.
//   --producers N   initial producers (asked on stdin if missing)
//   --consumers N   initial consumers (asked on stdin if missing)
//   --turns N       number of turns, default 100
//   --seed N        random seed 0..4294967295, default 1
//   --help
int RunHeadless(const std::vector<std::string>& args, std::istream& in,
                std::ostream& out, std::ostream& err);

}  // namespace ecosim
