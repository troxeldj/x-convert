// --- TOML emission (formatTomlElement and dotted-key rendering) ---

#include "toml_parser.hpp"

#include "../json_parser/json_parser.hpp"

#include <algorithm>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

namespace toml_emit_internal {

void emitMappingAsDotted(std::string& out, const std::string& prefix, const TomlElement& map,
                         const FormatEmitOptions& emitOpts);

bool arrayOfMappings(const TomlElement& arr) {
  if (!arr.isSequence() || arr.children.empty()) return false;
  for (const TomlElement& ch : arr.children) {
    if (!ch.isMapping()) return false;
  }
  return true;
}

void emitInnerMapping(std::string& out, const TomlElement& map, const FormatEmitOptions& emitOpts);

std::string formatScalar(const TomlElement& v) {
  switch (v.getType()) {
    case TomlType::Null:
      return "null";
    case TomlType::Bool:
      return v.asBool() ? "true" : "false";
    case TomlType::Int:
    case TomlType::Float:
      return v.getStringValue();
    case TomlType::String:
      return "\"" + escapeJsonString(v.getStringValue()) + "\"";
    case TomlType::Sequence: {
      std::string s = "[";
      for (size_t i = 0; i < v.children.size(); ++i) {
        if (i) s += ", ";
        s += formatScalar(v.children[i]);
      }
      return s + "]";
    }
    case TomlType::Mapping: {
      std::string s = "{ ";
      for (size_t i = 0; i < v.children.size(); ++i) {
        const TomlElement& m = v.children[i];
        if (i) s += ", ";
        s += "\"" + escapeJsonString(m.stringValue) + "\" = ";
        s += formatScalar(m.children[0]);
      }
      return s + " }";
    }
  }
  throw std::runtime_error("Unsupported TOML scalar form");
}

void emitMappingAsDotted(std::string& out, const std::string& prefix, const TomlElement& map,
                         const FormatEmitOptions& emitOpts) {
  std::vector<std::size_t> order(map.children.size());
  std::iota(order.begin(), order.end(), 0);
  if (emitOpts.sortObjectKeys) {
    std::sort(order.begin(), order.end(), [&map](std::size_t a, std::size_t b) {
      return map.children[a].stringValue < map.children[b].stringValue;
    });
  }
  for (std::size_t ix : order) {
    const TomlElement& entry = map.children[ix];
    const std::string& k = entry.stringValue;
    const TomlElement& val = entry.children[0];
    const std::string path = prefix.empty() ? k : prefix + "." + k;

    if (val.isMapping()) {
      emitMappingAsDotted(out, path, val, emitOpts);
    } else if (val.isSequence() && arrayOfMappings(val)) {
      for (const TomlElement& row : val.children) {
        out += "[[" + path + "]]\n";
        emitInnerMapping(out, row, emitOpts);
        out += "\n";
      }
    } else {
      out += path + " = " + formatScalar(val) + "\n";
    }
  }
}

void emitInnerMapping(std::string& out, const TomlElement& map, const FormatEmitOptions& emitOpts) {
  emitMappingAsDotted(out, "", map, emitOpts);
}

}  // namespace toml_emit_internal

std::string formatTomlElement(const TomlElement& element, std::size_t, const FormatEmitOptions& emitOpts) {
  using namespace toml_emit_internal;
  if (!element.isMapping()) return formatScalar(element) + "\n";
  std::string out;
  emitMappingAsDotted(out, "", element, emitOpts);
  if (!out.empty() && out.back() == '\n') out.pop_back();
  return out.empty() ? "" : out + "\n";
}
