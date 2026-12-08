// A very small test framework.
// Checks are plain code, NOT assert(), so they still run when NDEBUG is
// defined (Release builds).
//
//   TEST(name) { ... }       defines and registers a test case
//   CHECK(cond)              records a failure and keeps going
//   CHECK_EQ(a, b)           like CHECK(a == b) but prints both values
//   REQUIRE(cond)            records a failure and stops this test case
//   CHECK_THROWS(expr)       passes only if expr throws
#pragma once

#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace testfw {

struct TestCase {
  const char* name;
  void (*function)();
};

struct StopTest {};  // thrown by REQUIRE to leave the current test case

inline std::vector<TestCase>& Registry() {
  static std::vector<TestCase> registry;
  return registry;
}

struct State {
  long checks = 0;
  int failures_in_current = 0;
};

inline State& CurrentState() {
  static State state;
  return state;
}

struct Registrar {
  Registrar(const char* name, void (*function)()) {
    Registry().push_back({name, function});
  }
};

inline void ReportFailure(const char* file, int line, const std::string& text) {
  State& state = CurrentState();
  ++state.failures_in_current;
  if (state.failures_in_current <= 10) {  // do not flood the output
    std::cout << "    FAILED " << file << ":" << line << "  " << text << "\n";
  } else if (state.failures_in_current == 11) {
    std::cout << "    (further failures in this test are not printed)\n";
  }
}

template <typename A, typename B>
void CheckEqual(const A& a, const B& b, const char* a_text, const char* b_text,
                const char* file, int line) {
  ++CurrentState().checks;
  if (!(a == b)) {
    std::ostringstream text;
    text << a_text << " == " << b_text << "   (left = " << a
         << ", right = " << b << ")";
    ReportFailure(file, line, text.str());
  }
}

// Runs every registered test. An optional first argument filters by name.
inline int RunAll(int argc, char** argv) {
  const std::string filter = argc > 1 ? argv[1] : "";
  int run = 0;
  int failed = 0;
  for (const TestCase& test : Registry()) {
    if (!filter.empty() && std::string(test.name) != filter) continue;
    ++run;
    CurrentState().failures_in_current = 0;
    std::cout << "[ RUN ] " << test.name << "\n";
    try {
      test.function();
    } catch (const StopTest&) {
      // REQUIRE already recorded the failure.
    } catch (const std::exception& e) {
      ReportFailure(__FILE__, __LINE__,
                    std::string("unexpected exception: ") + e.what());
    } catch (...) {
      ReportFailure(__FILE__, __LINE__, "unexpected non-standard exception");
    }
    if (CurrentState().failures_in_current > 0) {
      ++failed;
      std::cout << "[ FAIL ] " << test.name << "\n";
    } else {
      std::cout << "[  OK  ] " << test.name << "\n";
    }
  }
  std::cout << "SUMMARY: " << run << " test cases, " << failed << " failed, "
            << CurrentState().checks << " checks\n";
  if (run == 0) {
    std::cout << "ERROR: no test case matched\n";
    return 1;
  }
  return failed == 0 ? 0 : 1;
}

}  // namespace testfw

#define TEST(name)                                         \
  static void name();                                      \
  static testfw::Registrar registrar_##name(#name, name);  \
  static void name()

#define CHECK(condition)                                                 \
  do {                                                                   \
    ++testfw::CurrentState().checks;                                     \
    if (!(condition)) {                                                  \
      testfw::ReportFailure(__FILE__, __LINE__, "CHECK(" #condition ")"); \
    }                                                                    \
  } while (0)

#define CHECK_EQ(a, b) \
  testfw::CheckEqual((a), (b), #a, #b, __FILE__, __LINE__)

#define REQUIRE(condition)                                                  \
  do {                                                                      \
    ++testfw::CurrentState().checks;                                        \
    if (!(condition)) {                                                     \
      testfw::ReportFailure(__FILE__, __LINE__, "REQUIRE(" #condition ")"); \
      throw testfw::StopTest();                                             \
    }                                                                       \
  } while (0)

#define CHECK_THROWS(expression)                                             \
  do {                                                                       \
    ++testfw::CurrentState().checks;                                         \
    bool threw_ = false;                                                     \
    try {                                                                    \
      expression;                                                            \
    } catch (...) {                                                          \
      threw_ = true;                                                         \
    }                                                                        \
    if (!threw_) {                                                           \
      testfw::ReportFailure(__FILE__, __LINE__,                              \
                            "expected an exception from: " #expression);     \
    }                                                                        \
  } while (0)
