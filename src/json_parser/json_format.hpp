#pragma once

#include "../format_registry.hpp"
#include "json_parser.hpp"

/// Registration bundle for the native JSON format (identity on CanonicalDocument).
inline FormatHandler makeJsonFormatHandler() {
  return {"json",
          [](const std::string& text) { return JsonParser(text).parse(); },
          [](const CanonicalDocument& json, const FormatEmitOptions& o) { return formatJsonElement(json, 0, o); },
          [](const std::string& text, const FormatEmitOptions& o) {
            return formatJsonElement(JsonParser(text).parse(), 0, o);
          }};
}
