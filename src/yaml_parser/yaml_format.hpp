#pragma once

#include "../format_registry.hpp"
#include "yaml_json_bridge.hpp"
#include "yaml_parser.hpp"

inline FormatHandler makeYamlFormatHandler() {
  return {"yaml",
          [](const std::string& text) {
            return yaml_json::yamlToJson(YamlParser(text).parse());
          },
          [](const CanonicalDocument& json, const FormatEmitOptions& o) {
            return formatYamlElement(yaml_json::jsonToYaml(json), 0, o);
          },
          [](const std::string& text, const FormatEmitOptions& o) {
            return formatYamlElement(YamlParser(text).parse(), 0, o);
          }};
}
