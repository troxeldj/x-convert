#include "load_tests.hpp"

#include "tests.hpp"

#include "../src/format_registry.hpp"
#include "../src/json_parser/json_parser.hpp"
#include "../src/toml_parser/toml_parser.hpp"
#include "../src/xml_parser/xml_parser.hpp"
#include "../src/yaml_parser/yaml_parser.hpp"
#include "../src/ini_parser/ini_parser.hpp"

#include <chrono>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

// Repeat count for generated payloads (tune for slower CI machines).
constexpr std::size_t kLargeRepeat = 5000;
constexpr std::size_t kSmallRepeat = 1000;

std::string makeLargeJsonArray(std::size_t n) {
  std::string s;
  s.reserve(n * 4 + 8);
  s += '[';
  for (std::size_t i = 0; i < n; ++i) {
    if (i) s += ',';
    s += std::to_string(i);
  }
  s += ']';
  return s;
}

std::string makeLargeYamlFlowArray(std::size_t n) {
  return makeLargeJsonArray(n);
}

std::string makeLargeTomlKeyLines(std::size_t n) {
  std::string s;
  s.reserve(n * 16);
  for (std::size_t i = 0; i < n; ++i) {
    s += "k_";
    s += std::to_string(i);
    s += " = ";
    s += std::to_string(i);
    s += '\n';
  }
  return s;
}

std::string makeLargeXmlItems(std::size_t n) {
  std::string s;
  s.reserve(n * 24 + 20);
  s += "<r>";
  for (std::size_t i = 0; i < n; ++i) {
    s += "<i>";
    s += std::to_string(i);
    s += "</i>";
  }
  s += "</r>";
  return s;
}

std::string makeLargeIniKeyLines(std::size_t n) {
  std::string s;
  s.reserve(n * 20 + 16);
  s += "[data]\n";
  for (std::size_t i = 0; i < n; ++i) {
    s += "k_";
    s += std::to_string(i);
    s += '=';
    s += std::to_string(i);
    s += '\n';
  }
  return s;
}

template <typename Fn>
void timed(const char* label, Fn&& fn) {
  const auto t0 = std::chrono::steady_clock::now();
  fn();
  const auto t1 = std::chrono::steady_clock::now();
  const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
  std::cout << "  (" << label << " " << ms << " ms)" << std::endl;
}

template <typename Fn>
long long timedMs(Fn&& fn) {
  const auto t0 = std::chrono::steady_clock::now();
  fn();
  const auto t1 = std::chrono::steady_clock::now();
  return std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
}

void assertLooseScaling(const char* label, long long smallMs, long long largeMs, std::size_t smallN, std::size_t largeN) {
  if (smallMs < 0 || largeMs < 0) throw std::runtime_error("Timing must be non-negative");
  if (smallN == 0 || largeN <= smallN) throw std::runtime_error("Invalid scaling sizes");
  const double ratio = static_cast<double>(largeMs + 1) / static_cast<double>(smallMs + 1);
  const double expectedGrowth = static_cast<double>(largeN) / static_cast<double>(smallN);
  // Keep this broad to avoid CI flakiness while still catching severe regressions.
  if (ratio > expectedGrowth * 4.0 + 2.0) {
    throw std::runtime_error(std::string("Unexpected scaling regression for ") + label);
  }
}

std::string makeDeepJsonNestedArrays(std::size_t depth) {
  std::string s;
  s.reserve(depth * 2 + 2);
  for (std::size_t i = 0; i < depth; ++i) s += '[';
  s += '0';
  for (std::size_t i = 0; i < depth; ++i) s += ']';
  return s;
}

std::string makeDeepTomlDottedPath(std::size_t depth) {
  std::string s;
  for (std::size_t i = 0; i < depth; ++i) {
    if (i) s += '.';
    s += "n";
    s += std::to_string(i);
  }
  s += " = 1\n";
  return s;
}

std::string makeDeepXml(std::size_t depth) {
  std::string s;
  for (std::size_t i = 0; i < depth; ++i) {
    s += "<n";
    s += std::to_string(i);
    s += '>';
  }
  s += "x";
  for (std::size_t i = depth; i-- > 0;) {
    s += "</n";
    s += std::to_string(i);
    s += '>';
  }
  return s;
}

std::string makeWideJsonObject(std::size_t n) {
  std::string s = "{";
  for (std::size_t i = 0; i < n; ++i) {
    if (i) s += ',';
    s += "\"k_";
    s += std::to_string(i);
    s += "\":";
    s += std::to_string(i);
  }
  s += "}";
  return s;
}

void testLoadLargeJson() {
  const std::string text = makeLargeJsonArray(kLargeRepeat);
  timed("parse", [&] {
    JsonElement root = JsonParser(text).parse();
    if (!root.isArray() || root.children.size() != kLargeRepeat) throw std::runtime_error("Large JSON array size mismatch");
    if (!root.children[0].isNumber() || root.children[0].asNumber() != 0.0) throw std::runtime_error("Large JSON first element");
    if (!root.children.back().isNumber() ||
        root.children.back().asNumber() != static_cast<double>(kLargeRepeat - 1)) {
      throw std::runtime_error("Large JSON last element");
    }
  });
}

void testLoadLargeYaml() {
  const std::string text = makeLargeYamlFlowArray(kLargeRepeat);
  timed("parse", [&] {
    YamlElement root = YamlParser(text).parse();
    if (!root.isSequence() || root.children.size() != kLargeRepeat) throw std::runtime_error("Large YAML sequence size mismatch");
    if (!root.children[0].isInt() || root.children[0].asInt() != 0) throw std::runtime_error("Large YAML first element");
  });
}

void testLoadLargeToml() {
  const std::string text = makeLargeTomlKeyLines(kLargeRepeat);
  timed("parse", [&] {
    TomlElement root = TomlParser(text).parseDocument();
    if (!root.isMapping() || root.children.size() != kLargeRepeat) throw std::runtime_error("Large TOML mapping size mismatch");
    std::string k0 = "k_0";
    if (!root[k0].isInt() || root[k0].asInt() != 0) throw std::runtime_error("Large TOML first key");
  });
}

void testLoadLargeXml() {
  const std::string text = makeLargeXmlItems(kLargeRepeat);
  timed("parse", [&] {
    XMLElement root = XMLParser(text).parse();
    if (!root.isOpenTag() || root.getName() != "r") throw std::runtime_error("Large XML root name");
    if (root.children.size() != kLargeRepeat) throw std::runtime_error("Large XML child count");
    if (!root.children[0].isOpenTag() || root.children[0].getName() != "i") throw std::runtime_error("Large XML child tag");
  });
}

void testLoadLargeIni() {
  const std::string text = makeLargeIniKeyLines(kLargeRepeat);
  timed("parse", [&] {
    JsonElement root = IniParser(text).parseDocument();
    if (!root.isObject()) throw std::runtime_error("Large INI root must be object");
    JsonElement& data = root["data"];
    if (!data.isObject() || data.children.size() != kLargeRepeat) throw std::runtime_error("Large INI section key count");
    std::string k0 = "k_0";
    if (!data[k0].isNumber() || data[k0].asNumber() != 0.0) throw std::runtime_error("Large INI first key");
  });
}

void testScalingGuardsForCoreParsers() {
  const long long jsonSmall = timedMs([&] { (void)JsonParser(makeLargeJsonArray(kSmallRepeat)).parse(); });
  const long long jsonLarge = timedMs([&] { (void)JsonParser(makeLargeJsonArray(kLargeRepeat)).parse(); });
  assertLooseScaling("json-parse", jsonSmall, jsonLarge, kSmallRepeat, kLargeRepeat);

  const long long tomlSmall = timedMs([&] { (void)TomlParser(makeLargeTomlKeyLines(kSmallRepeat)).parseDocument(); });
  const long long tomlLarge = timedMs([&] { (void)TomlParser(makeLargeTomlKeyLines(kLargeRepeat)).parseDocument(); });
  assertLooseScaling("toml-parse", tomlSmall, tomlLarge, kSmallRepeat, kLargeRepeat);

  const long long xmlSmall = timedMs([&] { (void)XMLParser(makeLargeXmlItems(kSmallRepeat)).parse(); });
  const long long xmlLarge = timedMs([&] { (void)XMLParser(makeLargeXmlItems(kLargeRepeat)).parse(); });
  assertLooseScaling("xml-parse", xmlSmall, xmlLarge, kSmallRepeat, kLargeRepeat);
}

void testDepthFocusedParsing() {
  const std::size_t jsonDepth = 256;
  JsonElement nestedJson = JsonParser(makeDeepJsonNestedArrays(jsonDepth)).parse();
  TEST_ASSERT(nestedJson.isArray(), "Expected deep JSON root array");

  const std::size_t yamlDepth = 128;
  YamlElement nestedYaml = YamlParser(makeDeepJsonNestedArrays(yamlDepth)).parse();
  TEST_ASSERT(nestedYaml.isSequence(), "Expected deep YAML flow sequence");

  const std::size_t tomlDepth = 64;
  TomlElement nestedToml = TomlParser(makeDeepTomlDottedPath(tomlDepth)).parseDocument();
  TEST_ASSERT(nestedToml.isMapping(), "Expected deep TOML mapping");

  const std::size_t xmlDepth = 128;
  XMLElement nestedXml = XMLParser(makeDeepXml(xmlDepth)).parse();
  TEST_ASSERT(nestedXml.isOpenTag(), "Expected deep XML root element");
}

void testWideKeyWorkloads() {
  const std::size_t wideCount = 4000;
  JsonElement jsonObj = JsonParser(makeWideJsonObject(wideCount)).parse();
  TEST_ASSERT(jsonObj.isObject() && jsonObj.children.size() == wideCount, "Expected wide JSON object");
  TEST_ASSERT(jsonObj["k_3999"].asNumber() == 3999.0, "Expected wide JSON last key");

  JsonElement iniObj = IniParser(makeLargeIniKeyLines(wideCount)).parseDocument();
  TEST_ASSERT(iniObj["data"]["k_3999"].asNumber() == 3999.0, "Expected wide INI last key");
}

void testLargeConversionPaths() {
  const FormatRegistry registry = defaultRegistry();
  const std::string largeJson = makeLargeJsonArray(2000);

  const std::string asYaml = convertFormats(registry, "json", "yaml", largeJson);
  const std::string backJson = convertFormats(registry, "yaml", "json", asYaml);
  JsonElement roundTrip = JsonParser(backJson).parse();
  TEST_ASSERT(roundTrip.isArray() && roundTrip.children.size() == 2000, "Expected JSON->YAML->JSON large round-trip");

  const std::string asIni = convertFormats(registry, "json", "ini", largeJson);
  const std::string backJsonFromIni = convertFormats(registry, "ini", "json", asIni);
  JsonElement roundTripIni = JsonParser(backJsonFromIni).parse();
  TEST_ASSERT(roundTripIni.isArray() && roundTripIni.children.size() == 2000, "Expected JSON->INI->JSON large round-trip");
}

}  // namespace

int runLoadTests() {
  return runSuite({
      {"LoadLargeJsonArray", testLoadLargeJson},
      {"LoadLargeYamlFlowArray", testLoadLargeYaml},
      {"LoadLargeTomlKeys", testLoadLargeToml},
      {"LoadLargeXmlSiblings", testLoadLargeXml},
      {"LoadLargeIniSection", testLoadLargeIni},
      {"LoadScalingGuardsForCoreParsers", testScalingGuardsForCoreParsers},
      {"LoadDepthFocusedParsing", testDepthFocusedParsing},
      {"LoadWideKeyWorkloads", testWideKeyWorkloads},
      {"LoadLargeConversionPaths", testLargeConversionPaths},
  });
}
