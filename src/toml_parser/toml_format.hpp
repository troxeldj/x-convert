#pragma once

#include "../format_registry.hpp"
#include "toml_json_bridge.hpp"
#include "toml_parser.hpp"

inline FormatHandler makeTomlFormatHandler() {
  return {"toml",
          [](const std::string& text) {
            return toml_json::tomlToJson(TomlParser(text).parseDocument());
          },
          [](const CanonicalDocument& json, const FormatEmitOptions& o) {
            return formatTomlElement(toml_json::jsonToToml(json), 0, o);
          },
          [](const std::string& text, const FormatEmitOptions& o) {
            return formatTomlElement(TomlParser(text).parseDocument(), 0, o);
          }};
}
