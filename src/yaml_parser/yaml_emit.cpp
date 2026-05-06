#include "yaml_parser.hpp"

#include "yaml_detail.hpp"

#include "../json_parser/json_parser.hpp"
#include "../string_utils.hpp"

#include <algorithm>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using yaml_detail::isPlainKeyToken;

std::string formatYamlKey(const std::string& k) {
  if (isPlainKeyToken(k)) return k;
  return "\"" + escapeJsonString(k) + "\"";
}

std::string formatYamlScalarOneLine(const YamlElement& element) {
  switch (element.getType()) {
    case YamlType::Null: return "null";
    case YamlType::Bool: return element.asBool() ? "true" : "false";
    case YamlType::Int:
    case YamlType::Float: return element.getStringValue();
    case YamlType::String: return "\"" + escapeJsonString(element.getStringValue()) + "\"";
    default: throw std::runtime_error("YAML emit: expected scalar");
  }
}

std::string formatYamlSequenceBlock(const YamlElement& element, std::size_t depth, const FormatEmitOptions& emitOpts);
std::string formatYamlMappingBlock(const YamlElement& element, std::size_t depth, const FormatEmitOptions& emitOpts);

std::string formatYamlCompositeBlock(const YamlElement& element, std::size_t depth, const FormatEmitOptions& emitOpts) {
  if (element.isSequence()) return formatYamlSequenceBlock(element, depth, emitOpts);
  if (element.isMapping()) return formatYamlMappingBlock(element, depth, emitOpts);
  return formatYamlScalarOneLine(element);
}

std::string formatYamlSequenceBlock(const YamlElement& element, std::size_t depth, const FormatEmitOptions& emitOpts) {
  if (element.children.empty()) return "[]";
  std::string out;
  const std::string pad = indentWithStep(depth, emitOpts.indentStep);
  for (const YamlElement& item : element.children) {
    if (item.isSequence() || item.isMapping()) {
      out += pad + "-\n";
      out += formatYamlCompositeBlock(item, depth + 1, emitOpts);
    } else {
      out += pad + "- " + formatYamlScalarOneLine(item) + "\n";
    }
  }
  return out;
}

std::string formatYamlMappingBlock(const YamlElement& element, std::size_t depth, const FormatEmitOptions& emitOpts) {
  if (element.children.empty()) return "{}";
  std::vector<std::size_t> order(element.children.size());
  std::iota(order.begin(), order.end(), 0);
  if (emitOpts.sortObjectKeys) {
    std::sort(order.begin(), order.end(), [&element](std::size_t a, std::size_t b) {
      return element.children[a].getStringValue() < element.children[b].getStringValue();
    });
  }
  std::string out;
  for (std::size_t ix : order) {
    const YamlElement& member = element.children[ix];
    const std::string& key = member.getStringValue();
    const YamlElement& val = member.children[0];
    const std::string ks = formatYamlKey(key);
    const std::string ind = indentWithStep(depth, emitOpts.indentStep);
    if (val.isSequence()) {
      out += ind + ks + ":\n";
      out += formatYamlSequenceBlock(val, depth + 1, emitOpts);
    } else if (val.isMapping()) {
      out += ind + ks + ":\n";
      out += formatYamlMappingBlock(val, depth + 1, emitOpts);
    } else {
      out += ind + ks + ": " + formatYamlScalarOneLine(val) + "\n";
    }
  }
  return out;
}

}  // namespace

std::string formatYamlElement(const YamlElement& element, std::size_t depth, const FormatEmitOptions& emitOpts) {
  switch (element.getType()) {
    case YamlType::Null:
    case YamlType::Bool:
    case YamlType::Int:
    case YamlType::Float:
    case YamlType::String:
      (void)depth;
      return formatYamlScalarOneLine(element);
    case YamlType::Sequence: return formatYamlSequenceBlock(element, depth, emitOpts);
    case YamlType::Mapping: return formatYamlMappingBlock(element, depth, emitOpts);
  }
  throw std::runtime_error("Unsupported YAML element type");
}
