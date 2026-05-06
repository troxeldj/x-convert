#include "load_tests.hpp"

#include "tests.hpp"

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

}  // namespace

int runLoadTests() {
  return runSuite({
      {"LoadLargeJsonArray", testLoadLargeJson},
      {"LoadLargeYamlFlowArray", testLoadLargeYaml},
      {"LoadLargeTomlKeys", testLoadLargeToml},
      {"LoadLargeXmlSiblings", testLoadLargeXml},
      {"LoadLargeIniSection", testLoadLargeIni},
  });
}
