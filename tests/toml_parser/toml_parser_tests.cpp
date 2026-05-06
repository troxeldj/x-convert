#include "toml_parser_tests.hpp"

#include "../tests.hpp"
#include "../../src/toml_parser/toml_parser.hpp"

#include <cmath>
#include <stdexcept>
#include <string>

namespace {
void testParseKeyValues() {
  const std::string doc = R"(title = "demo"
count = 42
pi = 3.14
enabled = true
)";
  TomlElement root = TomlParser(doc).parseDocument();
  if (!root.isMapping()) throw std::runtime_error("Expected root mapping");
  if (root["title"].getStringValue() != "demo") throw std::runtime_error("Expected title");
  if (!root["count"].isInt() || root["count"].asInt() != 42) throw std::runtime_error("Expected count");
  if (!root["pi"].isFloat() || std::fabs(root["pi"].asFloat() - 3.14) > 1e-9) throw std::runtime_error("Expected pi");
  if (!root["enabled"].isBool() || !root["enabled"].asBool()) throw std::runtime_error("Expected enabled");
}

void testParseTableHeader() {
  const std::string doc = R"([server]
host = "localhost"
port = 8080
)";
  TomlElement root = TomlParser(doc).parseDocument();
  TomlElement& srv = root["server"];
  if (!srv.isMapping()) throw std::runtime_error("Expected server table");
  if (srv["host"].getStringValue() != "localhost") throw std::runtime_error("Expected host");
  if (!srv["port"].isInt() || srv["port"].asInt() != 8080) throw std::runtime_error("Expected port");
}

void testParseArrayOfTables() {
  const std::string doc = R"([[items]]
name = "a"

[[items]]
name = "b"
)";
  TomlElement root = TomlParser(doc).parseDocument();
  TomlElement& items = root["items"];
  if (!items.isSequence() || items.children.size() != 2) throw std::runtime_error("Expected two items");
  if (items.children[0]["name"].getStringValue() != "a") throw std::runtime_error("Expected first name");
  if (items.children[1]["name"].getStringValue() != "b") throw std::runtime_error("Expected second name");
}

void testParseInlineTableAndArray() {
  const std::string doc = R"(nest = { x = 1 }
nums = [1, 2, 3]
)";
  TomlElement root = TomlParser(doc).parseDocument();
  if (!root["nest"]["x"].isInt() || root["nest"]["x"].asInt() != 1) throw std::runtime_error("Expected nested inline");
  TomlElement& nums = root["nums"];
  if (!nums.isSequence() || nums.children.size() != 3) throw std::runtime_error("Expected nums length 3");
}

void testNullKeyword() {
  TomlElement root = TomlParser("v = null").parseDocument();
  if (!root["v"].isNull()) throw std::runtime_error("Expected null extension");
}

void testParseExtendedScalars() {
  const std::string doc = R"(f = false
neg = -12
exp = 1.25e2
underscored = 1_000
hex = 0x2a
lit = 'raw\ttext'
uni = "\u0041"
)";
  TomlElement root = TomlParser(doc).parseDocument();
  if (!root["f"].isBool() || root["f"].asBool()) throw std::runtime_error("Expected false bool");
  if (!root["neg"].isInt() || root["neg"].asInt() != -12) throw std::runtime_error("Expected negative int");
  if (!root["exp"].isFloat() || std::fabs(root["exp"].asFloat() - 125.0) > 1e-9) throw std::runtime_error("Expected exponent float");
  if (!root["underscored"].isInt() || root["underscored"].asInt() != 1000) throw std::runtime_error("Expected underscored int");
  if (!root["hex"].isInt() || root["hex"].asInt() != 42) throw std::runtime_error("Expected hex int");
  if (!root["lit"].isString() || root["lit"].getStringValue() != "raw\\ttext") throw std::runtime_error("Expected literal string");
  if (!root["uni"].isString() || root["uni"].getStringValue() != "A") throw std::runtime_error("Expected unicode escape");
}

void testParseDottedAndQuotedKeys() {
  const std::string doc = R"("a.b".c = 1
[pkg."quoted.key"]
name = "ok"
)";
  TomlElement root = TomlParser(doc).parseDocument();
  if (!root["a.b"]["c"].isInt() || root["a.b"]["c"].asInt() != 1) throw std::runtime_error("Expected dotted path under quoted key");
  if (!root["pkg"]["quoted.key"]["name"].isString() || root["pkg"]["quoted.key"]["name"].getStringValue() != "ok") {
    throw std::runtime_error("Expected quoted segment in table path");
  }
}

void testParseRootScalarAndArrayDocuments() {
  TomlElement scalar = TomlParser("42").parseDocument();
  if (!scalar.isInt() || scalar.asInt() != 42) throw std::runtime_error("Expected root scalar document");

  TomlElement arr = TomlParser("[1, 2, 3]").parseDocument();
  if (!arr.isSequence() || arr.children.size() != 3) throw std::runtime_error("Expected root array document");
}

void testInvalidInputsThrow() {
  expectThrows(
      [] { (void)TomlParser("[broken\nx = 1\n").parseDocument(); },
      "Expected malformed table header to throw");
  expectThrows(
      [] { (void)TomlParser("flag = truex\n").parseDocument(); },
      "Expected invalid boolean token to throw");
  expectThrows(
      [] { (void)TomlParser("[a]\nx = 1\n[[a]]\ny = 2\n").parseDocument(); },
      "Expected [[ ]] conflict with existing non-sequence key");
  expectThrows(
      [] { (void)TomlParser("a = 1\na.b = 2\n").parseDocument(); },
      "Expected dotted key conflict to throw");
}
}  // namespace

int runTomlParserTests() {
  return runSuite({
      {"TomlParseKeyValues", testParseKeyValues},
      {"TomlParseTableHeader", testParseTableHeader},
      {"TomlParseArrayOfTables", testParseArrayOfTables},
      {"TomlParseInlineTableAndArray", testParseInlineTableAndArray},
      {"TomlParseNullKeyword", testNullKeyword},
      {"TomlParseExtendedScalars", testParseExtendedScalars},
      {"TomlParseDottedAndQuotedKeys", testParseDottedAndQuotedKeys},
      {"TomlParseRootScalarAndArrayDocuments", testParseRootScalarAndArrayDocuments},
      {"TomlInvalidInputsThrow", testInvalidInputsThrow},
  });
}
