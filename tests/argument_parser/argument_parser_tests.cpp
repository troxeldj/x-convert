#include "argument_parser_tests.hpp"

#include "../tests.hpp"
#include "../../src/argument_parser/argument_parser.hpp"

#include <initializer_list>
#include <string>
#include <vector>

namespace {
std::vector<char*> makeArgv(std::initializer_list<const char*> values) {
  std::vector<char*> argv;
  argv.reserve(values.size());
  for (const char* value : values) {
    argv.push_back(const_cast<char*>(value));
  }
  return argv;
}

ArgumentParser buildParser() {
  ArgumentParser parser("parser", "CLI parser test harness");
  parser.addArgument("-i", ARGUMENT_TYPE_VALUE, "Input format", true);
  parser.addArgument("-o", ARGUMENT_TYPE_VALUE, "Output format", false);
  parser.addArgument("-if", ARGUMENT_TYPE_VALUE, "Input filename", false);
  parser.addArgument("-of", ARGUMENT_TYPE_VALUE, "Output filename", false);
  parser.addArgument("-v", ARGUMENT_TYPE_FLAG, "Verbose mode", false);
  return parser;
}

void testParseAllArgumentsAnyOrder() {
  ArgumentParser parser = buildParser();
  std::vector<char*> argv = makeArgv({
      "parser",
      "-of",
      "output.yaml",
      "-i",
      "json",
      "-v",
      "-if",
      "input.json",
      "-o",
      "yaml",
  });

  parser.parse(static_cast<int>(argv.size()), argv.data());

  TEST_ASSERT(parser.hasValue("-i") && parser.getValue("-i") == "json", "Expected input format json");
  TEST_ASSERT(parser.hasValue("-if") && parser.getValue("-if") == "input.json", "Expected input filename input.json");
  TEST_ASSERT(parser.hasValue("-o") && parser.getValue("-o") == "yaml", "Expected output format yaml");
  TEST_ASSERT(parser.hasValue("-of") && parser.getValue("-of") == "output.yaml", "Expected output filename output.yaml");
  TEST_ASSERT(parser.hasValue("-v") && parser.getValue("-v") == "true", "Expected flag -v to be present");
}

void testParseWithoutOutput() {
  ArgumentParser parser = buildParser();
  std::vector<char*> argv = makeArgv({"parser", "-if", "input.json", "-i", "json"});

  parser.parse(static_cast<int>(argv.size()), argv.data());

  TEST_ASSERT(parser.hasValue("-i") && parser.getValue("-i") == "json", "Expected input format json");
  TEST_ASSERT(parser.hasValue("-if") && parser.getValue("-if") == "input.json", "Expected input filename input.json");
  TEST_ASSERT(!parser.hasValue("-o") && !parser.hasValue("-of"), "Expected output to be optional");
}

void testOutputFormatOrFileOptional() {
  {
    ArgumentParser parser = buildParser();
    std::vector<char*> argv = makeArgv({"parser", "-i", "json", "-if", "input.json", "-o", "yaml"});
    parser.parse(static_cast<int>(argv.size()), argv.data());
  }
  {
    ArgumentParser parser = buildParser();
    std::vector<char*> argv = makeArgv({"parser", "-i", "json", "-if", "input.json", "-of", "output.yaml"});
    parser.parse(static_cast<int>(argv.size()), argv.data());
  }
}

void testMissingInputThrows() {
  expectThrows(
      [] {
        ArgumentParser parser = buildParser();
        std::vector<char*> argv = makeArgv({"parser", "-if", "input.json"});
        parser.parse(static_cast<int>(argv.size()), argv.data());
      },
      "Expected missing input format to throw");
}

void testInputFormatWithoutFileAllowed() {
  ArgumentParser parser = buildParser();
  std::vector<char*> argv = makeArgv({"parser", "-i", "json"});
  parser.parse(static_cast<int>(argv.size()), argv.data());
}

void testUnknownArgumentThrows() {
  expectThrows(
      [] {
        ArgumentParser parser = buildParser();
        std::vector<char*> argv = makeArgv({"parser", "-i", "json", "-if", "input.json", "-x", "value"});
        parser.parse(static_cast<int>(argv.size()), argv.data());
      },
      "Expected unknown argument to throw");
}

void testDuplicateArgumentDefinitionThrows() {
  expectThrows(
      [] {
        ArgumentParser parser("parser", "test");
        parser.addArgument("-i", ARGUMENT_TYPE_VALUE, "Input format", true);
        parser.addArgument("-i", ARGUMENT_TYPE_VALUE, "Duplicate", true);
      },
      "Expected duplicate definition to throw");
}

void testDuplicateArgumentUsageThrows() {
  expectThrows(
      [] {
        ArgumentParser parser = buildParser();
        std::vector<char*> argv = makeArgv({"parser", "-i", "json", "-if", "input.json", "-i", "yaml"});
        parser.parse(static_cast<int>(argv.size()), argv.data());
      },
      "Expected duplicate parse usage to throw");
}
}  // namespace

int runArgumentParserTests() {
  return runSuite({
      {"ArgumentParserParseAllArgumentsAnyOrder", testParseAllArgumentsAnyOrder},
      {"ArgumentParserParseWithoutOutput", testParseWithoutOutput},
      {"ArgumentParserOutputFormatOrFileOptional", testOutputFormatOrFileOptional},
      {"ArgumentParserInputFormatWithoutFileAllowed", testInputFormatWithoutFileAllowed},
      {"ArgumentParserMissingInputThrows", testMissingInputThrows},
      {"ArgumentParserUnknownArgumentThrows", testUnknownArgumentThrows},
      {"ArgumentParserDuplicateDefinitionThrows", testDuplicateArgumentDefinitionThrows},
      {"ArgumentParserDuplicateUsageThrows", testDuplicateArgumentUsageThrows},
  });
}
