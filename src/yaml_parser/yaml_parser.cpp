#include "yaml_parser.hpp"

#include "yaml_block.hpp"

#include "../json_parser/json_parser.hpp"

#include <stdexcept>

YamlElement& YamlElement::operator[](const std::string& key) {
  if (type != YamlType::Mapping) throw std::runtime_error("Not a mapping");
  for (YamlElement& child : children) {
    if (child.isMapping() && child.stringValue == key && !child.children.empty()) return child.children[0];
  }
  throw std::runtime_error("Key not found: " + key);
}

bool YamlElement::asBool() const {
  if (type != YamlType::Bool) throw std::runtime_error("Not a bool");
  return stringValue == "true";
}

int YamlElement::asInt() const {
  if (type != YamlType::Int) throw std::runtime_error("Not an int");
  try {
    return std::stoi(stringValue);
  } catch (const std::exception&) {
    throw std::runtime_error("Value is not an int: " + stringValue);
  }
}

double YamlElement::asFloat() const {
  if (type != YamlType::Float) throw std::runtime_error("Not a float");
  try {
    return std::stod(stringValue);
  } catch (const std::exception&) {
    throw std::runtime_error("Value is not a float: " + stringValue);
  }
}

YamlElement YamlElement::operator+(const YamlElement& other) const {
  if (isInt() && other.isInt()) return YamlElement(YamlType::Int, std::to_string(asInt() + other.asInt()));
  if (isFloat() && other.isFloat()) return YamlElement(YamlType::Float, std::to_string(asFloat() + other.asFloat()));
  throw std::runtime_error("Invalid operand types for +: " + getStringValue() + " and " + other.getStringValue());
}

YamlElement YamlElement::operator-(const YamlElement& other) const {
  if (isInt() && other.isInt()) return YamlElement(YamlType::Int, std::to_string(asInt() - other.asInt()));
  if (isFloat() && other.isFloat()) return YamlElement(YamlType::Float, std::to_string(asFloat() - other.asFloat()));
  throw std::runtime_error("Invalid operand types for -: " + getStringValue() + " and " + other.getStringValue());
}

YamlElement YamlElement::operator*(const YamlElement& other) const {
  if (isInt() && other.isInt()) return YamlElement(YamlType::Int, std::to_string(asInt() * other.asInt()));
  if (isFloat() && other.isFloat()) return YamlElement(YamlType::Float, std::to_string(asFloat() * other.asFloat()));
  if (isString() && other.isInt()) {
    std::string result;
    int times = other.asInt();
    for (int j = 0; j < times; j++) result += stringValue;
    return YamlElement(YamlType::String, result);
  }
  if (isInt() && other.isString()) {
    std::string result;
    int times = asInt();
    for (int j = 0; j < times; j++) result += other.stringValue;
    return YamlElement(YamlType::String, result);
  }
  throw std::runtime_error("Invalid operand types for *: " + getStringValue() + " and " + other.getStringValue());
}

YamlElement YamlElement::operator/(const YamlElement& rhs) const {
  if (isInt() && rhs.isInt()) {
    int denominator = rhs.asInt();
    if (denominator == 0) throw std::runtime_error("Division by zero");
    return YamlElement(YamlType::Int, std::to_string(asInt() / denominator));
  }
  if (isFloat() && rhs.isFloat()) {
    double denominator = rhs.asFloat();
    if (denominator == 0) throw std::runtime_error("Division by zero");
    return YamlElement(YamlType::Float, std::to_string(asFloat() / denominator));
  }
  throw std::runtime_error("Invalid operand types for /: " + getStringValue() + " and " + rhs.getStringValue());
}

YamlElement YamlParser::parseString() {
  expect('"', "Expected '\"' at the beginning of a string");
  std::string result;
  while (!isAtEnd() && peek() != '"') {
    if (peek() == '\\') {
      advance();
      if (isAtEnd()) throw std::runtime_error("Unexpected end of input in string escape sequence");
      char escaped = advance();
      switch (escaped) {
        case '"': result += '"'; break;
        case '\\': result += '\\'; break;
        case '/': result += '/'; break;
        case 'b': result += '\b'; break;
        case 'f': result += '\f'; break;
        case 'n': result += '\n'; break;
        case 'r': result += '\r'; break;
        case 't': result += '\t'; break;
        default: throw std::runtime_error("Invalid escape sequence: \\" + std::string(1, escaped));
      }
    } else {
      result += advance();
    }
  }
  expect('"', "Expected '\"' at the end of a string");
  return YamlElement(YamlType::String, result);
}

YamlElement YamlParser::parseNull() {
  expectString("null", "Expected 'null'");
  return YamlElement(YamlType::Null);
}

YamlElement YamlParser::parseSequence() {
  expect('[', "Expected '[' at the beginning of a sequence");
  YamlElement sequence(YamlType::Sequence);
  while (true) {
    skipWhitespace();
    if (peek() == ']') {
      advance();
      break;
    }
    sequence.addChild(parseValue());
    skipWhitespace();
    if (peek() == ',')
      advance();
    else if (peek() != ']')
      throw std::runtime_error("Expected ',' or ']' in sequence");
  }
  return sequence;
}

YamlElement YamlParser::parseMapping() {
  expect('{', "Expected '{' at the beginning of a mapping");
  YamlElement mapping(YamlType::Mapping);
  while (true) {
    skipWhitespace();
    if (peek() == '}') {
      advance();
      break;
    }
    YamlElement key = parseString();
    skipWhitespace();
    expect(':', "Expected ':' after key in mapping");
    YamlElement value = parseValue();
    YamlElement member(YamlType::Mapping, key.stringValue);
    member.addChild(value);
    mapping.addChild(member);
    skipWhitespace();
    if (peek() == ',')
      advance();
    else if (peek() != '}')
      throw std::runtime_error("Expected ',' or '}' in mapping");
  }
  return mapping;
}

YamlElement YamlParser::parseNumber() {
  std::string numberStr;
  if (peek() == '-') numberStr += advance();
  bool hasDigits = false;
  while (peek() >= '0' && peek() <= '9') {
    numberStr += advance();
    hasDigits = true;
  }
  if (!hasDigits) throw std::runtime_error("Expected digit in number");

  if (peek() == '.') {
    numberStr += advance();
    while (peek() >= '0' && peek() <= '9') numberStr += advance();
    return YamlElement(YamlType::Float, numberStr);
  }
  return YamlElement(YamlType::Int, numberStr);
}

YamlElement YamlParser::parseBool() {
  if (matchString("true")) return YamlElement(YamlType::Bool, "true");
  if (matchString("false")) return YamlElement(YamlType::Bool, "false");
  throw std::runtime_error("Expected 'true' or 'false' for boolean value");
}

YamlElement YamlParser::parseValue() {
  skipWhitespace();
  if (isAtEnd()) throw std::runtime_error("Unexpected end of input");
  char c = peek();
  if (c == '"') return parseString();
  if (c == 'n') return parseNull();
  if (c == '[') return parseSequence();
  if (c == '{') return parseMapping();
  if (c == '-' || (c >= '0' && c <= '9')) return parseNumber();
  if (c == 't' || c == 'f') return parseBool();
  throw std::runtime_error(std::string("Unexpected character: ") + c);
}

YamlElement YamlParser::parseFlowFragment(const std::string& text) {
  try {
    YamlParser parser(text);
    YamlElement v = parser.parseValue();
    parser.skipWhitespace();
    if (!parser.isAtEnd()) return YamlElement(YamlType::String, text);
    return v;
  } catch (const std::runtime_error&) {
    return YamlElement(YamlType::String, text);
  }
}

YamlElement YamlParser::parse() {
  YamlParser flowLexer(source);
  try {
    YamlElement root = flowLexer.parseValue();
    flowLexer.skipWhitespace();
    if (!flowLexer.isAtEnd()) throw std::runtime_error("Unexpected trailing characters after YAML value");
    return root;
  } catch (const std::runtime_error&) {
    if (!yaml_block::shouldRetryAsBlock(source)) throw;
    return yaml_block::parseDocument(source);
  }
}

bool YamlParser::validate() {
  try {
    parse();
    return true;
  } catch (...) {
    return false;
  }
}
