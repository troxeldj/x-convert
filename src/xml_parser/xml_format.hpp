#pragma once

#include "../format_registry.hpp"
#include "xml_json_bridge.hpp"
#include "xml_parser.hpp"

inline FormatHandler makeXmlFormatHandler() {
  return {"xml",
          [](const std::string& text) { return xml_json::xmlToJson(XMLParser(text).parse()); },
          [](const CanonicalDocument& json, const FormatEmitOptions& o) {
            return formatXmlElement(xml_json::jsonToXml(json), 0, o);
          },
          [](const std::string& text, const FormatEmitOptions& o) {
            return formatXmlElement(XMLParser(text).parse(), 0, o);
          }};
}
