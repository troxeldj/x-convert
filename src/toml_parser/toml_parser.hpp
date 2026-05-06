#pragma once

#include "../element.hpp"
#include "../format_emit_options.hpp"
#include "../lexer.hpp"

#include <cstddef>
#include <string>
#include <vector>

enum class TomlType { Null, Bool, Int, Float, String, Sequence, Mapping };

class TomlElement : public Element<TomlElement, TomlType> {
public:
  using Element::Element;

  bool isNull() const { return type == TomlType::Null; }
  bool isBool() const { return type == TomlType::Bool; }
  bool isInt() const { return type == TomlType::Int; }
  bool isFloat() const { return type == TomlType::Float; }
  bool isString() const { return type == TomlType::String; }
  bool isSequence() const { return type == TomlType::Sequence; }
  bool isMapping() const { return type == TomlType::Mapping; }

  using Element::operator[];
  TomlElement& operator[](const std::string& key);

  bool asBool() const;
  int asInt() const;
  double asFloat() const;
};

std::string formatTomlElement(const TomlElement& root, std::size_t depth = 0,
                              const FormatEmitOptions& emitOpts = FormatEmitOptions{});

class TomlParser : public Lexer {
private:
  void skipCommentsAndSpace();
  static bool isBareChar(char c);
  std::string parseBareSegment();
  std::string parseBasicString(char delim);
  std::string parseLiteralString();
  std::vector<std::string> parseKeySegments();
  TomlElement parseNumberToken();
  TomlElement parseArray();
  TomlElement parseInlineTable();
  TomlElement parseValue();
  static TomlElement* findMappingValue(TomlElement* map, const std::string& key);
  void insertPath(TomlElement* map, const std::vector<std::string>& path, const TomlElement& value);
  TomlElement* navigateMapping(TomlElement& root, const std::vector<std::string>& path);
  TomlElement* navigateArrayOfTables(TomlElement& root, const std::vector<std::string>& path);
  void parseLineOrHeader(TomlElement& root, TomlElement*& current);

public:
  TomlParser() = delete;
  explicit TomlParser(const std::string& src) : Lexer(src) {}

  TomlElement parseDocument();
  bool validate();
};
