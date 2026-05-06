#pragma once

#include "../detail/flow_json_bridge.hpp"
#include "yaml_parser.hpp"

namespace yaml_json {

struct YamlFlowTraits {
  using Element = YamlElement;
  static constexpr YamlType KNull = YamlType::Null;
  static constexpr YamlType KBool = YamlType::Bool;
  static constexpr YamlType KInt = YamlType::Int;
  static constexpr YamlType KFloat = YamlType::Float;
  static constexpr YamlType KString = YamlType::String;
  static constexpr YamlType KSequence = YamlType::Sequence;
  static constexpr YamlType KMapping = YamlType::Mapping;

  static YamlElement makeNull() { return YamlElement(YamlType::Null); }
  static YamlElement makeBool(bool b) { return YamlElement(YamlType::Bool, b ? "true" : "false"); }
  static YamlElement makeInt(int i) { return YamlElement(YamlType::Int, std::to_string(i)); }
  static YamlElement makeFloat(double n) { return YamlElement(YamlType::Float, std::to_string(n)); }
  static YamlElement makeString(const std::string& s) { return YamlElement(YamlType::String, s); }
  static YamlElement makeEmptySequence() { return YamlElement(YamlType::Sequence); }
  static void sequenceAppend(YamlElement& seq, const YamlElement& item) { seq.addChild(item); }
  static YamlElement makeEmptyMapping() { return YamlElement(YamlType::Mapping); }
  static void mappingAppend(YamlElement& map, const std::string& key, const YamlElement& value) {
    YamlElement entry(YamlType::Mapping, key);
    entry.addChild(value);
    map.addChild(entry);
  }
};

inline YamlElement jsonToYaml(const JsonElement& json) {
  return flow_json_bridge_detail::json_to_flow<YamlFlowTraits>(json);
}

inline JsonElement yamlToJson(const YamlElement& yaml) {
  return flow_json_bridge_detail::flow_to_json<YamlFlowTraits>(yaml);
}

}  // namespace yaml_json
