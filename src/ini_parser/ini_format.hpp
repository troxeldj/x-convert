#pragma once

#include "../format_registry.hpp"
#include "ini_parser.hpp"

inline FormatHandler makeIniFormatHandler() {
  return {"ini",
          [](const std::string& text) { return IniParser(text).parseDocument(); },
          [](const CanonicalDocument& json, const FormatEmitOptions& o) { return formatIniFromJson(json, 0, o); },
          [](const std::string& text, const FormatEmitOptions& o) {
            return formatIniFromJson(IniParser(text).parseDocument(), 0, o);
          }};
}
