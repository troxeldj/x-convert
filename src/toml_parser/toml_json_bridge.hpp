#pragma once

#include "../detail/flow_json_bridge.hpp"
#include "toml_parser.hpp"

namespace toml_json {

struct TomlFlowTraits {
  using Element = TomlElement;
  static constexpr TomlType KNull = TomlType::Null;
  static constexpr TomlType KBool = TomlType::Bool;
  static constexpr TomlType KInt = TomlType::Int;
  static constexpr TomlType KFloat = TomlType::Float;
  static constexpr TomlType KString = TomlType::String;
  static constexpr TomlType KSequence = TomlType::Sequence;
  static constexpr TomlType KMapping = TomlType::Mapping;

  static TomlElement makeNull() { return TomlElement(TomlType::Null); }
  static TomlElement makeBool(bool b) { return TomlElement(TomlType::Bool, b ? "true" : "false"); }
  static TomlElement makeInt(int i) { return TomlElement(TomlType::Int, std::to_string(i)); }
  static TomlElement makeFloat(double n) { return TomlElement(TomlType::Float, std::to_string(n)); }
  static TomlElement makeString(const std::string& s) { return TomlElement(TomlType::String, s); }
  static TomlElement makeEmptySequence() { return TomlElement(TomlType::Sequence); }
  static void sequenceAppend(TomlElement& seq, const TomlElement& item) { seq.addChild(item); }
  static TomlElement makeEmptyMapping() { return TomlElement(TomlType::Mapping); }
  static void mappingAppend(TomlElement& map, const std::string& key, const TomlElement& value) {
    TomlElement entry(TomlType::Mapping, key);
    entry.addChild(value);
    map.addChild(entry);
  }
};

inline TomlElement jsonToToml(const JsonElement& json) {
  return flow_json_bridge_detail::json_to_flow<TomlFlowTraits>(json);
}

inline JsonElement tomlToJson(const TomlElement& tom) {
  return flow_json_bridge_detail::flow_to_json<TomlFlowTraits>(tom);
}

}  // namespace toml_json
