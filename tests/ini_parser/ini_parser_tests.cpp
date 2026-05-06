#include "ini_parser_tests.hpp"

#include "../tests.hpp"
#include "../../src/ini_parser/ini_parser.hpp"
#include "../../src/json_parser/json_parser.hpp"

namespace {

void testParseEmpty() {
  JsonElement root = IniParser("").parseDocument();
  TEST_ASSERT(root.isObject() && root.children.empty(), "Expected empty object");
}

void testParseMinimal() {
  JsonElement root = IniParser(loadFixture("ini/minimal.ini")).parseDocument();
  TEST_ASSERT(root.isObject(), "Expected object root");
  JsonElement& srv = root["server"];
  TEST_ASSERT(srv["host"].getStringValue() == "localhost", "Expected host");
  TEST_ASSERT(srv["port"].isNumber() && srv["port"].asNumber() == 8080.0, "Expected port 8080");
}

void testParseDefaultAndSection() {
  JsonElement root = IniParser(loadFixture("ini/default_and_section.ini")).parseDocument();
  JsonElement& def = root[kIniDefaultSection];
  TEST_ASSERT(def["level"].getStringValue() == "info", "Expected level info");
  TEST_ASSERT(def["verbose"].isBoolean() && !def["verbose"].asBoolean(), "Expected verbose false");
  JsonElement& app = root["app"];
  TEST_ASSERT(app["name"].getStringValue() == "demo", "Expected app name");
  TEST_ASSERT(app["count"].isNumber() && app["count"].asNumber() == 42.0, "Expected count 42");
}

void testDuplicateKeyLastWins() {
  JsonElement root = IniParser(loadFixture("ini/duplicate_key.ini")).parseDocument();
  TEST_ASSERT(root["sec"]["x"].getStringValue() == "second", "Expected duplicate key to keep last value");
}

void testCommentsIgnored() {
  JsonElement root = IniParser(loadFixture("ini/comments.ini")).parseDocument();
  TEST_ASSERT(root["main"]["key"].getStringValue() == "value", "Expected key=value under main");
}

void testQuotedValues() {
  JsonElement root = IniParser(loadFixture("ini/quoted.ini")).parseDocument();
  TEST_ASSERT(root["msg"]["text"].getStringValue() == "hello, world", "Expected comma in quoted text");
  TEST_ASSERT(root["msg"]["path"].getStringValue() == "C:\\share\\data", "Expected windows path");
}

void testNativeRoundTripFixture() {
  const std::string text = loadFixture("ini/default_and_section.ini");
  JsonElement a = IniParser(text).parseDocument();
  JsonElement b = IniParser(formatIniFromJson(a)).parseDocument();
  TEST_ASSERT_JSON_EQ(a, b, "INI native round-trip mismatch");
}

void testEmbeddedJsonRoundTrip() {
  JsonElement arr(JsonType::Array);
  arr.addChild(JsonElement(JsonType::Number, "1"));
  arr.addChild(JsonElement(JsonType::Number, "2"));
  arr.addChild(JsonElement(JsonType::Number, "3"));
  const std::string ini = formatIniFromJson(arr);
  JsonElement back = IniParser(ini).parseDocument();
  TEST_ASSERT_JSON_EQ(arr, back, "INI embedded array round-trip failed");
}

void testNestedObjectEnvelopeRoundTrip() {
  JsonElement inner(JsonType::Object);
  JsonElement nm(JsonType::Object, "n");
  nm.addChild(JsonElement(JsonType::Number, "99"));
  inner.addChild(nm);

  JsonElement root(JsonType::Object);
  JsonElement km(JsonType::Object, "k");
  km.addChild(inner);
  root.addChild(km);

  const std::string ini = formatIniFromJson(root);
  JsonElement got = IniParser(ini).parseDocument();
  TEST_ASSERT_JSON_EQ(root, got, "Nested object envelope round-trip failed");
}

void testMalformedInputThrows() {
  expectThrows(
      [] { (void)IniParser("[bad\nk=v\n").parseDocument(); },
      "Expected malformed section header to throw");
  expectThrows(
      [] { (void)IniParser("key_without_equals\n").parseDocument(); },
      "Expected missing '=' to throw");
  expectThrows(
      [] { (void)IniParser("=value\n").parseDocument(); },
      "Expected empty key to throw");
}

void testJsonEnvelopeMisuseThrows() {
  expectThrows(
      [] { (void)IniParser("[__json__]\nb64=\"e30=\"\n[extra]\na=1\n").parseDocument(); },
      "Expected extra section with __json__ envelope to throw");
  expectThrows(
      [] { (void)IniParser("[__json__]\nother=1\n").parseDocument(); },
      "Expected missing b64 to throw");
  expectThrows(
      [] { (void)IniParser("[__json__]\nb64=42\n").parseDocument(); },
      "Expected non-string b64 to throw");
  expectThrows(
      [] { (void)IniParser("[__json__]\nb64=\"%%%%\"\n").parseDocument(); },
      "Expected invalid base64 envelope to throw");
  expectThrows(
      [] { (void)IniParser("[__json__]\nb64=\"bm90LWpzb24=\"\n").parseDocument(); },
      "Expected decoded non-JSON envelope to throw");
}

}  // namespace

int runIniParserTests() {
  return runSuite({
      {"IniParseEmpty", testParseEmpty},
      {"IniParseMinimal", testParseMinimal},
      {"IniParseDefaultAndSection", testParseDefaultAndSection},
      {"IniDuplicateKeyLastWins", testDuplicateKeyLastWins},
      {"IniCommentsIgnored", testCommentsIgnored},
      {"IniQuotedValues", testQuotedValues},
      {"IniNativeRoundTripFixture", testNativeRoundTripFixture},
      {"IniEmbeddedJsonRoundTrip", testEmbeddedJsonRoundTrip},
      {"IniNestedObjectEnvelope", testNestedObjectEnvelopeRoundTrip},
      {"IniMalformedInputThrows", testMalformedInputThrows},
      {"IniJsonEnvelopeMisuseThrows", testJsonEnvelopeMisuseThrows},
  });
}
