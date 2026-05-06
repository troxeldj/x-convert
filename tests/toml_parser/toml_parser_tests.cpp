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
}  // namespace

int runTomlParserTests() {
  return runSuite({
      {"TomlParseKeyValues", testParseKeyValues},
      {"TomlParseTableHeader", testParseTableHeader},
      {"TomlParseArrayOfTables", testParseArrayOfTables},
      {"TomlParseInlineTableAndArray", testParseInlineTableAndArray},
      {"TomlParseNullKeyword", testNullKeyword},
  });
}
