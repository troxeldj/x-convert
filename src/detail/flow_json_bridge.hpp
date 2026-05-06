#pragma once

#include "../json_parser/json_parser.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>

namespace flow_json_bridge_detail {

template<class Tr>
typename Tr::Element json_to_flow(const JsonElement& json) {
  using El = typename Tr::Element;
  switch (json.getType()) {
    case JsonType::Null:
      return Tr::makeNull();
    case JsonType::Boolean:
      return Tr::makeBool(json.asBoolean());
    case JsonType::Number: {
      const double n = json.asNumber();
      double intpart;
      if (std::modf(n, &intpart) == 0.0 &&
          n >= static_cast<double>(std::numeric_limits<int>::min()) &&
          n <= static_cast<double>(std::numeric_limits<int>::max())) {
        return Tr::makeInt(static_cast<int>(n));
      }
      return Tr::makeFloat(n);
    }
    case JsonType::String:
      return Tr::makeString(json.getStringValue());
    case JsonType::Array: {
      El seq = Tr::makeEmptySequence();
      for (const JsonElement& child : json.children)
        Tr::sequenceAppend(seq, json_to_flow<Tr>(child));
      return seq;
    }
    case JsonType::Object: {
      El map = Tr::makeEmptyMapping();
      for (const JsonElement& member : json.children)
        Tr::mappingAppend(map, member.getStringValue(), json_to_flow<Tr>(member.children[0]));
      return map;
    }
  }
  throw std::runtime_error("Unsupported JSON type");
}

template<class Tr>
JsonElement flow_to_json(const typename Tr::Element& el) {
  using El = typename Tr::Element;
  switch (el.getType()) {
    case Tr::KNull:
      return JsonElement(JsonType::Null);
    case Tr::KBool:
      return JsonElement(JsonType::Boolean, el.asBool() ? "true" : "false");
    case Tr::KInt:
      return JsonElement(JsonType::Number, std::to_string(el.asInt()));
    case Tr::KFloat:
      return JsonElement(JsonType::Number, std::to_string(el.asFloat()));
    case Tr::KString:
      return JsonElement(JsonType::String, el.getStringValue());
    case Tr::KSequence: {
      JsonElement arr(JsonType::Array);
      for (const El& child : el.children)
        arr.addChild(flow_to_json<Tr>(child));
      return arr;
    }
    case Tr::KMapping: {
      JsonElement obj(JsonType::Object);
      for (const El& entry : el.children) {
        JsonElement member(JsonType::Object, entry.getStringValue());
        member.addChild(flow_to_json<Tr>(entry.children[0]));
        obj.addChild(member);
      }
      return obj;
    }
  }
  throw std::runtime_error("Unsupported structured type");
}

}  // namespace flow_json_bridge_detail
