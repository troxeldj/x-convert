#pragma once

#include "../json_parser/json_parser.hpp"
#include "xml_parser.hpp"

#include <stdexcept>
#include <string>
#include <unordered_map>

namespace xml_json {
namespace detail {

inline const JsonElement* jsonField(const JsonElement& object, const std::string& name) {
  if (!object.isObject()) return nullptr;
  for (const JsonElement& member : object.children) {
    if (member.getStringValue() == name && !member.children.empty()) return &member.children[0];
  }
  return nullptr;
}

inline JsonElement jsonString(const std::string& value) {
  return JsonElement(JsonType::String, value);
}

inline JsonElement jsonMember(const std::string& name, const JsonElement& value) {
  JsonElement member(JsonType::Object, name);
  member.addChild(value);
  return member;
}

inline std::string jsonScalarText(const JsonElement& value) {
  if (value.isNull()) return "";
  if (value.isBoolean() || value.isNumber() || value.isString()) return value.getStringValue();
  throw std::runtime_error("Expected JSON scalar value");
}

inline std::unordered_map<std::string, std::string> jsonAttributesToMap(const JsonElement& attributes) {
  std::unordered_map<std::string, std::string> map;
  for (const JsonElement& member : attributes.children) {
    if (member.children.empty()) throw std::runtime_error("Invalid XML attribute entry");
    map.emplace(member.getStringValue(), jsonScalarText(member.children[0]));
  }
  return map;
}

inline JsonElement xmlNodeToJson(const XMLElement& xml) {
  if (xml.isText()) {
    JsonElement node(JsonType::Object);
    node.addChild(jsonMember("type", jsonString("text")));
    node.addChild(jsonMember("text", jsonString(xml.getText())));
    return node;
  }

  if (xml.getName() == "null" && xml.children.empty()) return JsonElement(JsonType::Null);
  if (xml.getName() == "boolean" && !xml.children.empty()) {
    return JsonElement(JsonType::Boolean, xml.children[0].getText() == "true" ? "true" : "false");
  }
  if (xml.getName() == "number" && !xml.children.empty()) {
    return JsonElement(JsonType::Number, xml.children[0].getText());
  }
  if (xml.getName() == "string" && !xml.children.empty()) {
    return JsonElement(JsonType::String, xml.children[0].getText());
  }
  if (xml.getName() == "array") {
    JsonElement array(JsonType::Array);
    for (const XMLElement& item : xml.children) {
      if (item.getName() != "item" || item.children.empty()) throw std::runtime_error("Invalid XML array encoding");
      array.addChild(xmlNodeToJson(item.children[0]));
    }
    return array;
  }
  if (xml.getName() == "object") {
    JsonElement object(JsonType::Object);
    for (const XMLElement& entry : xml.children) {
      if (entry.getName() != "entry") throw std::runtime_error("Invalid XML object encoding");
      const auto key = entry.attributes.find("key");
      if (key == entry.attributes.end() || entry.children.empty()) throw std::runtime_error("Invalid XML object entry");
      object.addChild(jsonMember(key->second, xmlNodeToJson(entry.children[0])));
    }
    return object;
  }

  JsonElement node(JsonType::Object);
  node.addChild(jsonMember("type", jsonString("element")));
  node.addChild(jsonMember("name", jsonString(xml.getName())));

  JsonElement attributes(JsonType::Object);
  for (const auto& attribute : xml.getAttributes()) {
    attributes.addChild(jsonMember(attribute.first, jsonString(attribute.second)));
  }
  node.addChild(jsonMember("attributes", attributes));

  JsonElement children(JsonType::Array);
  for (const XMLElement& child : xml.children) {
    children.addChild(xmlNodeToJson(child));
  }
  node.addChild(jsonMember("children", children));
  return node;
}

inline XMLElement jsonNodeToXml(const JsonElement& json) {
  if (!json.isObject()) {
    if (json.isNull()) return XMLElement(XMLType::SelfClosingTag, "null");
    if (json.isBoolean()) {
      XMLElement node(XMLType::OpenTag, "boolean");
      XMLElement text(XMLType::Text);
      text.stringValue = json.asBoolean() ? "true" : "false";
      node.addChild(text);
      return node;
    }
    if (json.isNumber()) {
      XMLElement node(XMLType::OpenTag, "number");
      XMLElement text(XMLType::Text);
      text.stringValue = json.getStringValue();
      node.addChild(text);
      return node;
    }
    if (json.isString()) {
      XMLElement node(XMLType::OpenTag, "string");
      XMLElement text(XMLType::Text);
      text.stringValue = json.getStringValue();
      node.addChild(text);
      return node;
    }
    if (json.isArray()) {
      if (json.children.empty()) return XMLElement(XMLType::SelfClosingTag, "array");
      XMLElement array(XMLType::OpenTag, "array");
      for (const JsonElement& child : json.children) {
        XMLElement item(XMLType::OpenTag, "item");
        item.addChild(jsonNodeToXml(child));
        array.addChild(item);
      }
      return array;
    }
    throw std::runtime_error("Unsupported JSON value for XML conversion");
  }

  if (const JsonElement* type = jsonField(json, "type")) {
    const std::string nodeType = jsonScalarText(*type);
    if (nodeType == "text") {
      const JsonElement* text = jsonField(json, "text");
      if (text == nullptr) throw std::runtime_error("Missing XML text value");
      XMLElement node(XMLType::Text);
      node.stringValue = jsonScalarText(*text);
      return node;
    }

    if (nodeType != "element") throw std::runtime_error("Unsupported XML node type: " + nodeType);

    const JsonElement* name = jsonField(json, "name");
    if (name == nullptr) throw std::runtime_error("Missing XML element name");

    std::unordered_map<std::string, std::string> attributes;
    if (const JsonElement* attrs = jsonField(json, "attributes")) {
      attributes = jsonAttributesToMap(*attrs);
    }

    XMLElement element(XMLType::OpenTag, jsonScalarText(*name), attributes);
    if (const JsonElement* children = jsonField(json, "children")) {
      for (const JsonElement& child : children->children) {
        element.addChild(jsonNodeToXml(child));
      }
    }
    if (element.children.empty()) element.type = XMLType::SelfClosingTag;
    return element;
  }

  if (json.children.empty()) return XMLElement(XMLType::SelfClosingTag, "object");
  XMLElement element(XMLType::OpenTag, "object");
  for (const JsonElement& member : json.children) {
    XMLElement entry(XMLType::OpenTag, "entry", {{"key", member.getStringValue()}});
    entry.addChild(jsonNodeToXml(member.children[0]));
    element.addChild(entry);
  }
  return element;
}

}  // namespace detail

inline JsonElement xmlToJson(const XMLElement& xml) {
  return detail::xmlNodeToJson(xml);
}

inline XMLElement jsonToXml(const JsonElement& json) {
  return detail::jsonNodeToXml(json);
}

}  // namespace xml_json
