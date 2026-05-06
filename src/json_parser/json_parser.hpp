#pragma once

#include "../element.hpp"
#include "../format_emit_options.hpp"
#include "../lexer.hpp"

#include <cstddef>
#include <string>

enum class JsonType { Null, Boolean, Number, String, Array, Object };

class JsonElement : public Element<JsonElement, JsonType> {
public:
  using Element::Element;

  bool isObject() const { return type == JsonType::Object; }
  bool isNull() const { return type == JsonType::Null; }
  bool isBoolean() const { return type == JsonType::Boolean; }
  bool isNumber() const { return type == JsonType::Number; }
  bool isString() const { return type == JsonType::String; }
  bool isArray() const { return type == JsonType::Array; }

  using Element::operator[];
  JsonElement& operator[](const std::string& key);

  double asNumber() const;
  bool asBoolean() const;

  JsonElement operator+(const JsonElement& other) const;
  JsonElement operator-(const JsonElement& other) const;
  JsonElement operator*(const JsonElement& other) const;
  JsonElement operator/(const JsonElement& rhs) const;
};

std::string escapeJsonString(const std::string& value);
std::string formatJsonElement(const JsonElement& element, std::size_t depth = 0,
                              const FormatEmitOptions& emitOpts = FormatEmitOptions{});
/// Single-line JSON (no extra whitespace) for embedding in other formats (e.g. INI envelope).
std::string formatJsonCompact(const JsonElement& element);

class JsonParser : public Lexer {
private:
  JsonElement parseString();
  JsonElement parseNumber();
  JsonElement parseArray();
  JsonElement parseObject();
  JsonElement parseValue();

public:
  explicit JsonParser(const std::string& jsonString) : Lexer(jsonString) {}

  JsonElement parse();
  bool validate();
};
