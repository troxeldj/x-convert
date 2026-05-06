#include "conversion_tests.hpp"

#include "json_matrix_fixtures.hpp"
#include "tests.hpp"
#include "../src/format_emit_options.hpp"
#include "../src/format_registry.hpp"
#include "../src/xml_parser/xml_json_bridge.hpp"
#include "../src/xml_parser/xml_parser.hpp"
#include "../src/yaml_parser/yaml_json_bridge.hpp"
#include "../src/yaml_parser/yaml_parser.hpp"

#include <stdexcept>
#include <string>
#include <vector>

namespace {
JsonElement parseJsonFixture(const std::string& path) {
  return JsonParser(loadTextFixture(path)).parse();
}

YamlElement parseYamlFixture(const std::string& path) {
  return YamlParser(loadTextFixture(path)).parse();
}

XMLElement parseXmlText(const std::string& text) {
  return XMLParser(text).parse();
}

bool equalXmlSemantics(const XMLElement& a, const XMLElement& b) {
  if (a.type != b.type || a.name != b.name || a.stringValue != b.stringValue || a.attributes != b.attributes ||
      a.children.size() != b.children.size()) {
    return false;
  }
  for (size_t i = 0; i < a.children.size(); ++i) {
    if (!equalXmlSemantics(a.children[i], b.children[i])) return false;
  }
  return true;
}

void assertHandlerPrettyRoundTripJson(const FormatRegistry& registry, const char* formatName,
                                      const std::vector<std::string>& paths, const char* errorPrefix) {
  const FormatHandler* h = registry.find(formatName);
  if (!h) throw std::runtime_error(std::string(formatName) + " handler missing");
  for (const std::string& path : paths) {
    const std::string text = loadTextFixture(path);
    const JsonElement a = h->parseToJson(text);
    const JsonElement b = h->parseToJson(h->pretty(text, FormatEmitOptions{}));
    if (!jsonDeepEqual(a, b)) throw std::runtime_error(std::string(errorPrefix) + path);
  }
}

void assertXmlCanonicalRoundTrip(const std::string& xmlText, const std::string& labelForErrors) {
  const XMLElement source = parseXmlText(xmlText);
  const XMLElement roundTrip = xml_json::jsonToXml(xml_json::xmlToJson(source));
  if (!equalXmlSemantics(source, roundTrip))
    throw std::runtime_error("XML canonical round-trip mismatch: " + labelForErrors);
}

void testCrossFormatMatrix() {
  const FormatRegistry registry = defaultRegistry();
  const std::vector<std::string> names = registry.names();
  const std::vector<std::string> jsonFixturePaths = jsonMatrixFixturePaths();

  for (const std::string& path : jsonFixturePaths) {
    const CanonicalDocument ref = parseJsonFixture(path);
    for (const std::string& src : names) {
      const FormatHandler* srcHandler = registry.find(src);
      if (!srcHandler) continue;
      const std::string srcText = srcHandler->renderFromJson(ref, FormatEmitOptions{});
      for (const std::string& dst : names) {
        if (src == dst) continue;
        const FormatHandler* dstHandler = registry.find(dst);
        if (!dstHandler) continue;
        const std::string converted = convertFormats(registry, src, dst, srcText);
        const CanonicalDocument got = dstHandler->parseToJson(converted);
        if (!jsonDeepEqual(ref, got)) {
          throw std::runtime_error("Cross-format mismatch for fixture " + path + " (" + src + " -> " + dst + ")");
        }
      }
    }
  }
}

void testPrettySmokePerFormat() {
  const FormatRegistry registry = defaultRegistry();
  const JsonElement ref = parseJsonFixture(fixtureRelPath("json/null.json"));
  for (const std::string& name : registry.names()) {
    const FormatHandler* h = registry.find(name);
    TEST_ASSERT(h != nullptr, "format handler missing");
    const std::string text = h->renderFromJson(ref, FormatEmitOptions{});
    const std::string prettyOut = convertFormats(registry, name, name, text);
    const JsonElement got = h->parseToJson(prettyOut);
    if (!jsonDeepEqual(ref, got)) throw std::runtime_error("Pretty round-trip failed for format: " + name);
  }
}

void testTomlFixtureRoundTripThroughCanonical() {
  const FormatRegistry registry = defaultRegistry();
  assertHandlerPrettyRoundTripJson(registry, "toml",
                                   {fixtureRelPath("toml/minimal.toml"), fixtureRelPath("toml/table.toml"),
                                    fixtureRelPath("toml/nested.toml")},
                                   "TOML handler round-trip mismatch: ");
}

void testIniFixtureRoundTripThroughCanonical() {
  const FormatRegistry registry = defaultRegistry();
  assertHandlerPrettyRoundTripJson(registry, "ini",
                                   {fixtureRelPath("ini/minimal.ini"), fixtureRelPath("ini/default_and_section.ini"),
                                    fixtureRelPath("ini/duplicate_key.ini"), fixtureRelPath("ini/comments.ini"),
                                    fixtureRelPath("ini/quoted.ini")},
                                   "INI handler round-trip mismatch: ");
}

void testXmlFixtureRoundTripThroughCanonical() {
  const std::vector<std::string> paths = {
      fixtureRelPath("xml/book.xml"),
      fixtureRelPath("xml/root_lines.xml"),
  };
  for (const std::string& path : paths) assertXmlCanonicalRoundTrip(loadTextFixture(path), path);
}

void testYamlFixtureRoundTripThroughCanonical() {
  const FormatRegistry registry = defaultRegistry();
  assertHandlerPrettyRoundTripJson(
      registry, "yaml",
      {fixtureRelPath("yaml/null.yaml"),    fixtureRelPath("yaml/true.yaml"),     fixtureRelPath("yaml/false.yaml"),
       fixtureRelPath("yaml/int.yaml"),     fixtureRelPath("yaml/float.yaml"),    fixtureRelPath("yaml/string.yaml"),
       fixtureRelPath("yaml/sequence.yaml"), fixtureRelPath("yaml/mapping.yaml"), fixtureRelPath("yaml/valid1.yaml"),
       fixtureRelPath("yaml/valid2.yaml"),   fixtureRelPath("yaml/nested_flow.yaml"),
       fixtureRelPath("yaml/block_mapping.yaml"), fixtureRelPath("yaml/block_sequence.yaml"),
       fixtureRelPath("yaml/block_nested.yaml"), fixtureRelPath("yaml/block_comment.yaml")},
      "YAML handler round-trip mismatch: ");
}

void testXmlLiteralsRoundTripThroughCanonical() {
  const std::vector<std::string> literals = {
      "<book id=\"1\"><title>Seven</title><pages>123</pages><empty/></book>",
      "<root><line>Hello</line><line>World</line></root>",
  };
  for (const std::string& xmlText : literals) assertXmlCanonicalRoundTrip(xmlText, xmlText);
}

void testTypeMappings() {
  JsonElement numberJson = parseJsonFixture(fixtureRelPath("json/number.json"));
  YamlElement fromJsonNumber = yaml_json::jsonToYaml(numberJson);
  TEST_ASSERT(fromJsonNumber.isFloat() && jsonNearlyEqual(fromJsonNumber.asFloat(), 123.45),
              "Expected JSON number to map to YAML float 123.45");

  YamlElement intYaml = parseYamlFixture(fixtureRelPath("yaml/int.yaml"));
  JsonElement fromYamlInt = yaml_json::yamlToJson(intYaml);
  TEST_ASSERT(fromYamlInt.isNumber() && jsonNearlyEqual(fromYamlInt.asNumber(), -42.0),
              "Expected YAML int to map to JSON number -42");

  TEST_ASSERT(yaml_json::jsonToYaml(parseJsonFixture(fixtureRelPath("json/true.json"))).asBool(),
              "Expected JSON true to map to YAML true");

  JsonElement falseJson = yaml_json::yamlToJson(parseYamlFixture(fixtureRelPath("yaml/false.yaml")));
  TEST_ASSERT(falseJson.isBoolean() && !falseJson.asBoolean(), "Expected YAML false to map to JSON false");

  XMLElement xml = parseXmlText("<note lang=\"en\"><body>hello</body></note>");
  TEST_ASSERT(equalXmlSemantics(xml, xml_json::jsonToXml(xml_json::xmlToJson(xml))),
              "Expected XML to map to JSON and back cleanly");
}
}  // namespace

int runConversionTests() {
  return runSuite({
      {"ConversionCrossFormatMatrix", testCrossFormatMatrix},
      {"ConversionPrettySmokePerFormat", testPrettySmokePerFormat},
      {"ConversionYamlFixtureRoundTrip", testYamlFixtureRoundTripThroughCanonical},
      {"ConversionTomlFixtureRoundTrip", testTomlFixtureRoundTripThroughCanonical},
      {"ConversionIniFixtureRoundTrip", testIniFixtureRoundTripThroughCanonical},
      {"ConversionXmlLiteralsRoundTrip", testXmlLiteralsRoundTripThroughCanonical},
      {"ConversionXmlFixtureRoundTrip", testXmlFixtureRoundTripThroughCanonical},
      {"ConversionTypeMappings", testTypeMappings},
  });
}
