#include "json_parser_tests.hpp"

#include "../tests.hpp"
#include "../../src/json_parser/json_parser.hpp"

#include <string>

namespace {
void testParseNull() {
  JsonElement result = JsonParser(loadFixture("json/null.json")).parse();
  TEST_ASSERT(result.isNull(), "Expected null");
}

void testParseBoolean() {
  JsonElement result = JsonParser(loadFixture("json/true.json")).parse();
  TEST_ASSERT(result.isBoolean() && result.asBoolean(), "Expected true");

  result = JsonParser(loadFixture("json/false.json")).parse();
  TEST_ASSERT(result.isBoolean() && !result.asBoolean(), "Expected false");
}

void testParseNumber() {
  JsonElement result = JsonParser(loadFixture("json/number.json")).parse();
  TEST_ASSERT(result.isNumber() && result.asNumber() == 123.45, "Expected 123.45");
}

void testParseString() {
  JsonElement result = JsonParser(loadFixture("json/string.json")).parse();
  TEST_ASSERT(result.isString() && result.getStringValue() == "Hello, World!", "Expected 'Hello, World!'");
}

void testParseArray() {
  JsonElement result = JsonParser(loadFixture("json/array.json")).parse();
  TEST_ASSERT(result.isArray() && result.children.size() == 3, "Expected array of size 3");
  TEST_ASSERT(result.children[0].isNumber() && result.children[0].asNumber() == 1, "Expected first element to be 1");
  TEST_ASSERT(result.children[1].isString() && result.children[1].getStringValue() == "two",
                "Expected second element to be 'two'");
  TEST_ASSERT(result.children[2].isNull(), "Expected third element to be null");
}

void testParseObject() {
  JsonElement result = JsonParser(loadFixture("json/object.json")).parse();
  TEST_ASSERT(result.isObject() && result.children.size() == 2, "Expected object with 2 members");
  TEST_ASSERT(result["key1"].isNumber() && result["key1"].asNumber() == 123, "Expected 'key1' to be 123");
  TEST_ASSERT(result["key2"].isString() && result["key2"].getStringValue() == "value", "Expected 'key2' to be 'value'");
}

void testParseArrayWithWhitespace() {
  JsonParser parser(padWithWhitespace("[1, 2, 3]"));
  JsonElement result = parser.parse();
  TEST_ASSERT(result.isArray() && result.children.size() == 3, "Expected array with whitespace padding");
}

void testParseObjectWithWhitespace() {
  JsonParser parser(padWithWhitespace("{\"a\": true, \"b\": null}"));
  JsonElement result = parser.parse();
  TEST_ASSERT(result.isObject() && result["a"].isBoolean() && result["a"].asBoolean(),
              "Expected padded object to parse");
  TEST_ASSERT(result["b"].isNull(), "Expected padded object null member");
}

void testParseStringEscapes() {
  JsonParser parser("\"a\\nb\\tc\\u0041\"");
  JsonElement result = parser.parse();
  TEST_ASSERT(result.isString() && result.getStringValue() == "a\nb\tcA", "Expected decoded escape sequences");
}

void testParseNumberExponent() {
  JsonParser parser("1.5e2");
  JsonElement result = parser.parse();
  TEST_ASSERT(result.isNumber() && result.asNumber() == 150.0, "Expected exponent number to parse as 150");
}

void testParseRejectsLoneMinus() {
  expectThrows([] { (void)JsonParser("-").parse(); }, "Expected lone '-' to throw");
}

void testParseRejectsControlCharInString() {
  expectThrows([] { (void)JsonParser(std::string("\"a\x01""b\"")).parse(); },
               "Expected raw control character in string to throw");
}

void testParseRejectsMalformedUnicodeEscape() {
  expectThrows([] { (void)JsonParser("\"\\u12\"").parse(); }, "Expected short \\u escape to throw");
  expectThrows([] { (void)JsonParser("\"\\u12G4\"").parse(); }, "Expected invalid hex in \\u escape to throw");
}

void testParseRejectsMalformedNumberSyntax() {
  expectThrows([] { (void)JsonParser("1.").parse(); }, "Expected missing fraction digits to throw");
  expectThrows([] { (void)JsonParser("1e").parse(); }, "Expected missing exponent digits to throw");
  expectThrows([] { (void)JsonParser("1e+").parse(); }, "Expected missing signed exponent digits to throw");
}

void testParseRejectsEmptyOrWhitespaceOnlyInput() {
  expectThrows([] { (void)JsonParser("").parse(); }, "Expected empty JSON input to throw");
  expectThrows([] { (void)JsonParser(" \n\t ").parse(); }, "Expected whitespace-only JSON input to throw");
}

void testValidate() {
  JsonParser parser(loadFixture("json/valid_for_validate.json"));
  TEST_ASSERT(parser.validate(), "Expected valid JSON");

  parser = JsonParser(loadFixture("json/invalid_for_validate.json"));
  TEST_ASSERT(!parser.validate(), "Expected invalid JSON");
}

void testParseEmptyObject() {
  JsonElement a = JsonParser(loadFixture("json/empty_object.json")).parse();
  JsonElement b = JsonParser("{}").parse();
  TEST_ASSERT_JSON_EQ(a, b, "Expected empty object");
  TEST_ASSERT(a.isObject() && a.children.size() == 0, "Expected empty object");
}

void testParseEmptyArray() {
  JsonElement a = JsonParser(loadFixture("json/empty_array.json")).parse();
  JsonElement b = JsonParser("[]").parse();
  TEST_ASSERT_JSON_EQ(a, b, "Expected empty array");
  TEST_ASSERT(a.isArray() && a.children.size() == 0, "Expected empty array");
}

void testParseNestedEqualsCanonicalForm() {
  const std::string compact =
      "{\"user\":{\"id\":1,\"tags\":[\"alpha\",\"beta\"]},\"items\":[null,7.5],\"meta\":{\"ok\":true}}";
  JsonElement got = JsonParser(loadFixture("json/nested.json")).parse();
  JsonElement want = JsonParser(compact).parse();
  TEST_ASSERT_JSON_EQ(got, want, "Expected nested document to match canonical parse");
}

void testParseNumberZero() {
  JsonElement a = JsonParser(loadFixture("json/number_zero.json")).parse();
  TEST_ASSERT(a.isNumber() && a.asNumber() == 0.0, "Expected 0");
}

void testParseNumberNegativeExponent() {
  JsonElement a = JsonParser(loadFixture("json/number_negative_exp.json")).parse();
  TEST_ASSERT(a.isNumber(), "Expected number");
  TEST_ASSERT_NEAR(a.asNumber(), -0.000123, "Expected -1.23e-4");
}

void testParseUnicodeEscape() {
  JsonElement a = JsonParser(loadFixture("json/unicode_escape.json")).parse();
  std::string expected;
  expected += static_cast<char>(0xC3);
  expected += static_cast<char>(0xA9);
  expected += "lan";
  TEST_ASSERT(a.isString() && a.getStringValue() == expected,
              "Expected \\u00e9lan to decode to UTF-8 eacute-lan");
}

void testParseRejectsInvalidSyntax() {
  expectThrows([] { (void)JsonParser("[1,2").parse(); }, "Expected truncated array to throw");
  expectThrows([] { (void)JsonParser("{\"a\":}").parse(); }, "Expected missing value after colon to throw");
  expectThrows([] { (void)JsonParser("{\"a\":1").parse(); }, "Expected unclosed object to throw");
  expectThrows([] { (void)JsonParser("[1,2,3] 4").parse(); }, "Expected trailing tokens after value to throw");
  expectThrows([] { (void)JsonParser(",1").parse(); }, "Expected leading comma to throw");
}
}  // namespace

int runJsonParserTests() {
  return runSuite({
      {"TestParseNull", testParseNull},
      {"TestParseBoolean", testParseBoolean},
      {"TestParseNumber", testParseNumber},
      {"TestParseString", testParseString},
      {"TestParseArray", testParseArray},
      {"TestParseObject", testParseObject},
      {"TestParseArrayWithWhitespace", testParseArrayWithWhitespace},
      {"TestParseObjectWithWhitespace", testParseObjectWithWhitespace},
      {"TestParseStringEscapes", testParseStringEscapes},
      {"TestParseNumberExponent", testParseNumberExponent},
      {"TestParseRejectsLoneMinus", testParseRejectsLoneMinus},
      {"TestParseRejectsControlCharInString", testParseRejectsControlCharInString},
      {"TestParseRejectsMalformedUnicodeEscape", testParseRejectsMalformedUnicodeEscape},
      {"TestParseRejectsMalformedNumberSyntax", testParseRejectsMalformedNumberSyntax},
      {"TestParseRejectsEmptyOrWhitespaceOnlyInput", testParseRejectsEmptyOrWhitespaceOnlyInput},
      {"TestValidate", testValidate},
      {"TestParseEmptyObject", testParseEmptyObject},
      {"TestParseEmptyArray", testParseEmptyArray},
      {"TestParseNestedEqualsCanonicalForm", testParseNestedEqualsCanonicalForm},
      {"TestParseNumberZero", testParseNumberZero},
      {"TestParseNumberNegativeExponent", testParseNumberNegativeExponent},
      {"TestParseUnicodeEscape", testParseUnicodeEscape},
      {"TestParseRejectsInvalidSyntax", testParseRejectsInvalidSyntax},
  });
}
