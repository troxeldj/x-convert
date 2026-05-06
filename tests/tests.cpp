#include "tests.hpp"

#include <cmath>

#include "argument_parser/argument_parser_tests.hpp"
#include "json_parser/json_parser_tests.hpp"
#include "xml_parser/xml_parser_tests.hpp"
#include "yaml_parser/yaml_parser_tests.hpp"
#include "toml_parser/toml_parser_tests.hpp"
#include "ini_parser/ini_parser_tests.hpp"
#include "load_tests.hpp"
#include "conversion_tests.hpp"
#include "cli_tests.hpp"

#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

bool jsonNearlyEqual(double a, double b) { return std::fabs(a - b) <= 1e-9; }

bool jsonDeepEqual(const JsonElement& a, const JsonElement& b) {
  if (a.getType() != b.getType()) return false;
  switch (a.getType()) {
    case JsonType::Null:
      return true;
    case JsonType::Boolean:
      return a.asBoolean() == b.asBoolean();
    case JsonType::Number:
      return jsonNearlyEqual(a.asNumber(), b.asNumber());
    case JsonType::String:
      return a.getStringValue() == b.getStringValue();
    case JsonType::Array:
      if (a.children.size() != b.children.size()) return false;
      for (size_t i = 0; i < a.children.size(); ++i) {
        if (!jsonDeepEqual(a.children[i], b.children[i])) return false;
      }
      return true;
    case JsonType::Object:
      if (a.children.size() != b.children.size()) return false;
      for (size_t i = 0; i < a.children.size(); ++i) {
        const JsonElement& l = a.children[i];
        const JsonElement& r = b.children[i];
        if (l.getStringValue() != r.getStringValue()) return false;
        if (l.children.size() != 1 || r.children.size() != 1) return false;
        if (!jsonDeepEqual(l.children[0], r.children[0])) return false;
      }
      return true;
  }
  return false;
}

TestCase::TestCase(const std::string& testName, void (*func)())
    : name(testName), testFunction(func) {}

bool TestCase::run() {
  try {
    testFunction();
    return true;
  } catch (const std::exception& e) {
    lastError = e.what();
    return false;
  } catch (...) {
    lastError = "unknown exception";
    return false;
  }
}

std::string loadTextFixture(const std::string& path) {
  std::ifstream in(path);
  if (!in) throw std::runtime_error("Failed to open fixture: " + path);
  std::ostringstream ss;
  ss << in.rdbuf();
  return ss.str();
}

std::string padWithWhitespace(const std::string& value) {
  return "\n \t" + value + "  \n\t";
}

bool runTest(TestCase& test) {
  std::cout << "Running " << test.name << "... ";
  if (test.run()) {
    std::cout << "PASSED" << std::endl;
    return true;
  }
  std::cout << "FAILED";
  if (!test.lastError.empty()) std::cout << " (" << test.lastError << ")";
  std::cout << std::endl;
  return false;
}

int runSuite(std::initializer_list<TestCase> tests) {
  int failures = 0;
  for (TestCase test : tests) {
    if (!runTest(test)) ++failures;
  }
  return failures;
}

int runTests() {
  return runArgumentParserTests()
       + runJsonParserTests()
       + runXmlParserTests()
       + runYamlParserTests()
       + runTomlParserTests()
       + runIniParserTests()
       + runLoadTests()
       + runConversionTests()
       + runCliTests();
}
