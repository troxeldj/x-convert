#pragma once

#include "../src/json_parser/json_parser.hpp"

#include <initializer_list>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

/// Prefer over manual `if (!x) throw ...` in tests.
#define TEST_ASSERT(cond, msg) \
  do { \
    if (!(cond)) throw std::runtime_error(msg); \
  } while (0)

#define TEST_ASSERT_JSON_EQ(a, b, msg) TEST_ASSERT(jsonDeepEqual((a), (b)), (msg))

#define TEST_ASSERT_NEAR(a, b, msg) TEST_ASSERT(jsonNearlyEqual((a), (b)), (msg))

/// Prefix for paths under `tests/test_data/` (e.g. `"json/null.json"`).
inline std::string fixtureRelPath(const std::string& relativeUnderTestData) {
  return std::string("tests/test_data/") + relativeUnderTestData;
}

bool jsonNearlyEqual(double a, double b);
bool jsonDeepEqual(const JsonElement& a, const JsonElement& b);

std::string loadTextFixture(const std::string& path);

/// Load fixture text using a path relative to `tests/test_data/` (same as `fixtureRelPath`).
inline std::string loadFixture(const std::string& relativeUnderTestData) {
  return loadTextFixture(fixtureRelPath(relativeUnderTestData));
}

/// Runs `f`; if it does not throw `std::exception`, fails with `message`.
template <typename F>
void expectThrows(F&& f, const char* message) {
  try {
    std::forward<F>(f)();
  } catch (const std::exception&) {
    return;
  }
  throw std::runtime_error(message);
}

class TestCase {
public:
  std::string name;
  void (*testFunction)();
  std::string lastError;

  TestCase(const std::string& testName, void (*func)());
  bool run();
};

std::string padWithWhitespace(const std::string& value);
bool runTest(TestCase& test);
int runSuite(std::initializer_list<TestCase> tests);
int runTests();
