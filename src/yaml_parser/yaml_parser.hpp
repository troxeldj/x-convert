#pragma once

#include "../element.hpp"
#include "../format_emit_options.hpp"
#include "../lexer.hpp"

#include <cstddef>
#include <string>

enum class YamlType {
  Null,
  Bool,
  Int,
  Float,
  String,
  Sequence,
  Mapping
};

class YamlElement : public Element<YamlElement, YamlType> {
public:
  using Element::Element;

  bool isNull() const { return type == YamlType::Null; }
  bool isBool() const { return type == YamlType::Bool; }
  bool isInt() const { return type == YamlType::Int; }
  bool isFloat() const { return type == YamlType::Float; }
  bool isString() const { return type == YamlType::String; }
  bool isSequence() const { return type == YamlType::Sequence; }
  bool isMapping() const { return type == YamlType::Mapping; }

  using Element::operator[];
  YamlElement& operator[](const std::string& key);

  bool asBool() const;
  int asInt() const;
  double asFloat() const;

  YamlElement operator+(const YamlElement& other) const;
  YamlElement operator-(const YamlElement& other) const;
  YamlElement operator*(const YamlElement& other) const;
  YamlElement operator/(const YamlElement& rhs) const;
};

std::string formatYamlElement(const YamlElement& element, std::size_t depth = 0,
                              const FormatEmitOptions& emitOpts = FormatEmitOptions{});

class YamlParser : public Lexer {
private:
  YamlElement parseString();
  YamlElement parseNull();
  YamlElement parseSequence();
  YamlElement parseMapping();
  YamlElement parseNumber();
  YamlElement parseBool();
  YamlElement parseValue();

public:
  YamlParser() = delete;
  explicit YamlParser(const std::string& yamlString) : Lexer(yamlString) {}

  /// Parses one flow-style value from `text`; if parsing fails or trailing junk remains, returns a string scalar.
  static YamlElement parseFlowFragment(const std::string& text);

  YamlElement parse();
  bool validate();
};
