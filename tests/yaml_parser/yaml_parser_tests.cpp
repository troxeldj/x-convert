#include "yaml_parser_tests.hpp"

#include "../tests.hpp"
#include "../../src/yaml_parser/yaml_parser.hpp"

#include <string>

namespace {
void testParseNull() {
  YamlElement result = YamlParser(loadFixture("yaml/null.yaml")).parse();
  TEST_ASSERT(result.isNull(), "Expected null");
}

void testParseBool() {
  YamlElement result = YamlParser(loadFixture("yaml/true.yaml")).parse();
  TEST_ASSERT(result.isBool() && result.asBool(), "Expected true");

  result = YamlParser(loadFixture("yaml/false.yaml")).parse();
  TEST_ASSERT(result.isBool() && !result.asBool(), "Expected false");
}

void testParseInt() {
  YamlElement result = YamlParser(loadFixture("yaml/int.yaml")).parse();
  TEST_ASSERT(result.isInt() && result.asInt() == -42, "Expected -42");
}

void testParseFloat() {
  YamlElement result = YamlParser(loadFixture("yaml/float.yaml")).parse();
  TEST_ASSERT(result.isFloat(), "Expected float");
  TEST_ASSERT_NEAR(result.asFloat(), 123.5, "Unexpected float value");
}

void testParseString() {
  YamlElement result = YamlParser(loadFixture("yaml/string.yaml")).parse();
  TEST_ASSERT(result.isString() && result.getStringValue() == "Hello\nYAML", "Expected escaped string");
}

void testParseSequence() {
  YamlElement result = YamlParser(loadFixture("yaml/sequence.yaml")).parse();
  TEST_ASSERT(result.isSequence() && result.children.size() == 5, "Expected sequence size 5");
  TEST_ASSERT(result.children[0].isInt() && result.children[0].asInt() == 1, "Expected first element int 1");
  TEST_ASSERT(result.children[1].isFloat(), "Expected second element float");
  TEST_ASSERT(result.children[2].isBool() && !result.children[2].asBool(), "Expected third element false");
  TEST_ASSERT(result.children[3].isString() && result.children[3].getStringValue() == "x",
              "Expected fourth element string x");
  TEST_ASSERT(result.children[4].isNull(), "Expected fifth element null");
}

void testParseMapping() {
  YamlElement result = YamlParser(loadFixture("yaml/mapping.yaml")).parse();
  TEST_ASSERT(result.isMapping() && result.children.size() == 3, "Expected mapping with 3 members");
  TEST_ASSERT(result["name"].isString() && result["name"].getStringValue() == "Ada", "Expected name Ada");
  TEST_ASSERT(result["age"].isInt() && result["age"].asInt() == 31, "Expected age 31");
  TEST_ASSERT(result["active"].isBool() && result["active"].asBool(), "Expected active true");
}

void testParseSequenceWithWhitespace() {
  YamlParser parser(padWithWhitespace("[1, 2.5, false]"));
  YamlElement result = parser.parse();
  TEST_ASSERT(result.isSequence() && result.children.size() == 3, "Expected padded sequence");
}

void testParseMappingWithWhitespace() {
  YamlParser parser(padWithWhitespace("{\"name\": \"Ada\", \"active\": true}"));
  YamlElement result = parser.parse();
  TEST_ASSERT(result.isMapping() && result["name"].getStringValue() == "Ada" && result["active"].asBool(),
              "Expected padded mapping to parse");
}

void testOperatorsAndConversions() {
  YamlElement i1(YamlType::Int, "6");
  YamlElement i2(YamlType::Int, "2");
  YamlElement f1(YamlType::Float, "7.5");
  YamlElement f2(YamlType::Float, "2.5");
  YamlElement s(YamlType::String, "ha");

  TEST_ASSERT((i1 + i2).asInt() == 8, "Int add failed");
  TEST_ASSERT((i1 - i2).asInt() == 4, "Int subtract failed");
  TEST_ASSERT((i1 * i2).asInt() == 12, "Int multiply failed");
  TEST_ASSERT((i1 / i2).asInt() == 3, "Int divide failed");

  TEST_ASSERT_NEAR((f1 + f2).asFloat(), 10.0, "Float add failed");
  TEST_ASSERT_NEAR((f1 - f2).asFloat(), 5.0, "Float subtract failed");
  TEST_ASSERT_NEAR((f1 * f2).asFloat(), 18.75, "Float multiply failed");
  TEST_ASSERT_NEAR((f1 / f2).asFloat(), 3.0, "Float divide failed");

  TEST_ASSERT((s * YamlElement(YamlType::Int, "3")).getStringValue() == "hahaha", "String repeat failed");
  TEST_ASSERT((YamlElement(YamlType::Int, "2") * s).getStringValue() == "haha", "Int-string repeat failed");
}

void testValidate() {
  YamlParser valid1(loadFixture("yaml/valid1.yaml"));
  YamlParser valid2(loadFixture("yaml/valid2.yaml"));
  TEST_ASSERT(valid1.validate() && valid2.validate(), "Expected valid YAML values");

  YamlParser invalid1(loadFixture("yaml/invalid1.yaml"));
  YamlParser invalid2(loadFixture("yaml/invalid2.yaml"));
  YamlParser invalid3(loadFixture("yaml/invalid3.yaml"));
  TEST_ASSERT(!invalid1.validate() && !invalid2.validate() && !invalid3.validate(), "Expected invalid YAML values");
}

void testParseNestedFlow() {
  YamlElement root = YamlParser(loadFixture("yaml/nested_flow.yaml")).parse();
  TEST_ASSERT(root.isMapping(), "Expected root mapping");
  YamlElement& outer = root["outer"];
  TEST_ASSERT(outer.isMapping(), "Expected outer mapping");
  YamlElement& innerSeq = outer["inner"];
  TEST_ASSERT(innerSeq.isSequence() && innerSeq.children.size() == 2, "Expected inner sequence of two");
  TEST_ASSERT(innerSeq.children[0].isBool() && innerSeq.children[0].asBool(), "Expected inner[0] true");
  TEST_ASSERT(innerSeq.children[1].isBool() && !innerSeq.children[1].asBool(), "Expected inner[1] false");
  TEST_ASSERT(outer["count"].isInt() && outer["count"].asInt() == 3, "Expected count 3");
  TEST_ASSERT(root["leaf"].isNull(), "Expected leaf null");
}

void testParseBlockMapping() {
  YamlElement result = YamlParser(loadFixture("yaml/block_mapping.yaml")).parse();
  TEST_ASSERT(result.isMapping() && result.children.size() == 3, "Expected mapping with 3 members");
  TEST_ASSERT(result["name"].isString() && result["name"].getStringValue() == "Ada", "Expected name Ada");
  TEST_ASSERT(result["age"].isInt() && result["age"].asInt() == 31, "Expected age 31");
  TEST_ASSERT(result["active"].isBool() && result["active"].asBool(), "Expected active true");
}

void testParseBlockSequence() {
  YamlElement result = YamlParser(loadFixture("yaml/block_sequence.yaml")).parse();
  TEST_ASSERT(result.isSequence() && result.children.size() == 5, "Expected block sequence size 5");
}

void testParseBlockNestedMatchesFlow() {
  YamlElement a = YamlParser(loadFixture("yaml/block_nested.yaml")).parse();
  YamlElement b = YamlParser(loadFixture("yaml/nested_flow.yaml")).parse();
  TEST_ASSERT(a["outer"]["count"].asInt() == b["outer"]["count"].asInt(), "Block nested mismatch");
}

void testParseBlockComment() {
  YamlElement root = YamlParser(loadFixture("yaml/block_comment.yaml")).parse();
  TEST_ASSERT(root["foo"].isInt() && root["foo"].asInt() == 1, "Expected foo 1");
  TEST_ASSERT(root["bar"].isString() && root["bar"].getStringValue() == "hello", "Expected bar hello");
}

void testParseBlockTabIndentThrows() {
  expectThrows(
      [] {
        YamlParser p("\tfoo: 1\n");
        (void)p.parse();
      },
      "Expected tab in YAML indent to throw");
}

void testParseBlockDocumentMarkers() {
  YamlElement root = YamlParser("---\nkey: 7\n...\n").parse();
  TEST_ASSERT(root.isMapping(), "Expected mapping root with document markers");
  TEST_ASSERT(root["key"].isInt() && root["key"].asInt() == 7, "Expected key value under marker-wrapped document");
}

void testParseBlockQuotedKey() {
  YamlElement root = YamlParser("\"quoted key\": 3\n").parse();
  TEST_ASSERT(root.isMapping(), "Expected mapping root");
  TEST_ASSERT(root["quoted key"].isInt() && root["quoted key"].asInt() == 3, "Expected quoted key to parse");
}

void testParseUnsupportedYamlTokensAsScalars() {
  YamlElement a = YamlParser("v: |\n").parse();
  TEST_ASSERT(a["v"].isString() && a["v"].getStringValue() == "|", "Expected '|' to remain scalar");
  YamlElement b = YamlParser("v: &anchor\n").parse();
  TEST_ASSERT(b["v"].isString() && b["v"].getStringValue() == "&anchor", "Expected anchor token to remain scalar");
  YamlElement c = YamlParser("v: !tag\n").parse();
  TEST_ASSERT(c["v"].isString() && c["v"].getStringValue() == "!tag", "Expected tag token to remain scalar");
}

void testBlockIndentBoundaryFailures() {
  expectThrows(
      [] {
        YamlParser p("a:\n  b: 1\n c: 2\n");
        (void)p.parse();
      },
      "Expected indent mismatch to throw");
  expectThrows(
      [] {
        YamlParser p("a:\n");
        (void)p.parse();
      },
      "Expected missing nested value to throw");
}

void testInvalidInputsThrow() {
  expectThrows(
      [] {
        YamlParser p(loadFixture("yaml/invalid_bool_trailing.yaml"));
        (void)p.parse();
      },
      "Expected trailing invalid bool input to throw");
  expectThrows(
      [] {
        YamlParser p(loadFixture("yaml/invalid_token.yaml"));
        (void)p.parse();
      },
      "Expected bad token in sequence to throw");

  expectThrows(
      [] {
        YamlElement a(YamlType::Int, "4");
        YamlElement zero(YamlType::Int, "0");
        (void)(a / zero);
      },
      "Expected divide by zero to throw");

  expectThrows(
      [] {
        YamlElement b(YamlType::Bool, "true");
        (void)b.asInt();
      },
      "Expected wrong conversion to throw");
}
}  // namespace

int runYamlParserTests() {
  return runSuite({
      {"YamlParseNull", testParseNull},
      {"YamlParseBool", testParseBool},
      {"YamlParseInt", testParseInt},
      {"YamlParseFloat", testParseFloat},
      {"YamlParseString", testParseString},
      {"YamlParseSequence", testParseSequence},
      {"YamlParseMapping", testParseMapping},
      {"YamlParseSequenceWithWhitespace", testParseSequenceWithWhitespace},
      {"YamlParseMappingWithWhitespace", testParseMappingWithWhitespace},
      {"YamlParseNestedFlow", testParseNestedFlow},
      {"YamlParseBlockMapping", testParseBlockMapping},
      {"YamlParseBlockSequence", testParseBlockSequence},
      {"YamlParseBlockNestedMatchesFlow", testParseBlockNestedMatchesFlow},
      {"YamlParseBlockComment", testParseBlockComment},
      {"YamlParseBlockTabIndentThrows", testParseBlockTabIndentThrows},
      {"YamlParseBlockDocumentMarkers", testParseBlockDocumentMarkers},
      {"YamlParseBlockQuotedKey", testParseBlockQuotedKey},
      {"YamlParseUnsupportedYamlTokensAsScalars", testParseUnsupportedYamlTokensAsScalars},
      {"YamlBlockIndentBoundaryFailures", testBlockIndentBoundaryFailures},
      {"YamlOperatorsAndConversions", testOperatorsAndConversions},
      {"YamlValidate", testValidate},
      {"YamlInvalidInputsThrow", testInvalidInputsThrow},
  });
}
