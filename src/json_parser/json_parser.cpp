#include "json_parser.hpp"

#include "../string_utils.hpp"

#include <algorithm>
#include <numeric>
#include <stdexcept>
#include <vector>

std::string escapeJsonString(const std::string& value) {
  std::string out;
  out.reserve(value.size());
  for (char c : value) {
    switch (c) {
      case '"': out += "\\\""; break;
      case '\\': out += "\\\\"; break;
      case '\n': out += "\\n"; break;
      case '\r': out += "\\r"; break;
      case '\t': out += "\\t"; break;
      case '\b': out += "\\b"; break;
      case '\f': out += "\\f"; break;
      default: out += c; break;
    }
  }
  return out;
}

JsonElement& JsonElement::operator[](const std::string& key) {
  if (type != JsonType::Object) throw std::runtime_error("Not an object");
  for (JsonElement& member : children) {
    if (member.type == JsonType::Object && member.stringValue == key) return member.children[0];
  }
  throw std::runtime_error("Key not found: " + key);
}

double JsonElement::asNumber() const {
  try { return std::stod(stringValue); }
  catch (const std::exception&) { throw std::runtime_error("Value is not a number: " + stringValue); }
}

bool JsonElement::asBoolean() const {
  if (stringValue == "true") return true;
  if (stringValue == "false") return false;
  throw std::runtime_error("Value is not a boolean: " + stringValue);
}

JsonElement JsonElement::operator+(const JsonElement& other) const {
  switch (type) {
    case JsonType::String:
      return JsonElement(JsonType::String, stringValue + other.stringValue);
    case JsonType::Number:
      if (other.type == JsonType::String) return JsonElement(JsonType::String, stringValue + other.stringValue);
      if (other.type == JsonType::Number) return JsonElement(JsonType::Number, std::to_string(asNumber() + other.asNumber()));
      throw std::runtime_error("Invalid operand type for +: " + other.getStringValue());
    default:
      throw std::runtime_error("Invalid operand type for +: " + stringValue);
  }
}

JsonElement JsonElement::operator-(const JsonElement& other) const {
  if (type == JsonType::Number && other.type == JsonType::Number) return JsonElement(JsonType::Number, std::to_string(asNumber() - other.asNumber()));
  throw std::runtime_error("Invalid operand type for -: " + stringValue + " and " + other.getStringValue());
}

JsonElement JsonElement::operator*(const JsonElement& other) const {
  switch (type) {
    case JsonType::Number:
      if (other.type == JsonType::Number) return JsonElement(JsonType::Number, std::to_string(asNumber() * other.asNumber()));
      throw std::runtime_error("Invalid operand type for *: " + stringValue + " and " + other.getStringValue());
    case JsonType::String:
      if (other.type == JsonType::Number) {
        int times = static_cast<int>(other.asNumber());
        std::string result;
        for (int i = 0; i < times; i++) result += stringValue;
        return JsonElement(JsonType::String, result);
      }
      throw std::runtime_error("Invalid operand type for *: " + stringValue + " and " + other.getStringValue());
    default:
      throw std::runtime_error("Invalid operand type for *: " + stringValue);
  }
}

JsonElement JsonElement::operator/(const JsonElement& rhs) const {
  if (type == JsonType::Number && rhs.type == JsonType::Number) {
    double denominator = rhs.asNumber();
    if (denominator == 0) throw std::runtime_error("Division by zero");
    return JsonElement(JsonType::Number, std::to_string(asNumber() / denominator));
  }
  throw std::runtime_error("Invalid operand type for /: " + stringValue + " and " + rhs.getStringValue());
}

std::string formatJsonElement(const JsonElement& element, std::size_t depth, const FormatEmitOptions& emitOpts) {
  const std::string pad = indentWithStep(depth, emitOpts.indentStep);
  switch (element.getType()) {
    case JsonType::Null: return "null";
    case JsonType::Boolean: return element.asBoolean() ? "true" : "false";
    case JsonType::Number: return element.getStringValue();
    case JsonType::String: return "\"" + escapeJsonString(element.getStringValue()) + "\"";
    case JsonType::Array: {
      if (element.children.empty()) return "[]";
      std::string formatted = "[\n";
      for (std::size_t i = 0; i < element.children.size(); ++i) {
        formatted += indentWithStep(depth + 1, emitOpts.indentStep) +
                     formatJsonElement(element.children[i], depth + 1, emitOpts);
        formatted += (i + 1 < element.children.size()) ? ",\n" : "\n";
      }
      return formatted + pad + "]";
    }
    case JsonType::Object: {
      if (element.children.empty()) return "{}";
      std::vector<std::size_t> order(element.children.size());
      std::iota(order.begin(), order.end(), 0);
      if (emitOpts.sortObjectKeys) {
        std::sort(order.begin(), order.end(), [&element](std::size_t a, std::size_t b) {
          return element.children[a].getStringValue() < element.children[b].getStringValue();
        });
      }
      std::string formatted = "{\n";
      for (std::size_t i = 0; i < order.size(); ++i) {
        const JsonElement& member = element.children[order[i]];
        formatted += indentWithStep(depth + 1, emitOpts.indentStep) + "\"" +
                     escapeJsonString(member.getStringValue()) + "\": ";
        formatted += formatJsonElement(member.children[0], depth + 1, emitOpts);
        formatted += (i + 1 < order.size()) ? ",\n" : "\n";
      }
      return formatted + pad + "}";
    }
  }
  throw std::runtime_error("Unsupported JSON element type");
}

std::string formatJsonCompact(const JsonElement& element) {
  switch (element.getType()) {
    case JsonType::Null:
      return "null";
    case JsonType::Boolean:
      return element.asBoolean() ? "true" : "false";
    case JsonType::Number:
      return element.getStringValue();
    case JsonType::String:
      return "\"" + escapeJsonString(element.getStringValue()) + "\"";
    case JsonType::Array: {
      std::string s = "[";
      for (std::size_t i = 0; i < element.children.size(); ++i) {
        if (i) s += ",";
        s += formatJsonCompact(element.children[i]);
      }
      return s + "]";
    }
    case JsonType::Object: {
      std::string s = "{";
      for (std::size_t i = 0; i < element.children.size(); ++i) {
        if (i) s += ",";
        const JsonElement& member = element.children[i];
        s += "\"" + escapeJsonString(member.getStringValue()) + "\":";
        s += formatJsonCompact(member.children[0]);
      }
      return s + "}";
    }
  }
  throw std::runtime_error("Unsupported JSON element type");
}

JsonElement JsonParser::parseString() {
  expect('"', "Expected '\"' at the beginning of a string");
  std::string result;
  while (!isAtEnd()) {
    char c = advance();
    if (c == '"') return JsonElement(JsonType::String, result);
    if (c == '\\') {
      if (isAtEnd()) throw std::runtime_error("Unexpected end of input in string escape sequence");
      char escape = advance();
      switch (escape) {
        case '"': result += '"'; break;
        case '\\': result += '\\'; break;
        case '/': result += '/'; break;
        case 'b': result += '\b'; break;
        case 'f': result += '\f'; break;
        case 'n': result += '\n'; break;
        case 'r': result += '\r'; break;
        case 't': result += '\t'; break;
        case 'u': {
          if (index + 4 > source.size()) throw std::runtime_error("Invalid \\u escape: not enough hex digits");
          unsigned int codepoint = 0;
          for (int i = 0; i < 4; ++i) {
            char hex = advance();
            codepoint <<= 4;
            if (hex >= '0' && hex <= '9') codepoint |= static_cast<unsigned int>(hex - '0');
            else if (hex >= 'a' && hex <= 'f') codepoint |= static_cast<unsigned int>(hex - 'a' + 10);
            else if (hex >= 'A' && hex <= 'F') codepoint |= static_cast<unsigned int>(hex - 'A' + 10);
            else throw std::runtime_error(std::string("Invalid hex digit in \\u escape: ") + hex);
          }
          appendUtf8(result, codepoint);
          break;
        }
        default: throw std::runtime_error(std::string("Invalid escape sequence: \\") + escape);
      }
      continue;
    }
    if (static_cast<unsigned char>(c) < 0x20) {
      throw std::runtime_error("Unescaped control character in string");
    }
    result += c;
  }
  throw std::runtime_error("Unexpected end of input in string");
}

JsonElement JsonParser::parseNumber() {
  std::string numberStr;
  if (peek() == '-') numberStr += advance();

  bool hasIntDigits = false;
  while (peek() >= '0' && peek() <= '9') { numberStr += advance(); hasIntDigits = true; }
  if (!hasIntDigits) throw std::runtime_error("Invalid number: missing integer digits");

  if (peek() == '.') {
    numberStr += advance();
    bool hasFracDigits = false;
    while (peek() >= '0' && peek() <= '9') { numberStr += advance(); hasFracDigits = true; }
    if (!hasFracDigits) throw std::runtime_error("Invalid number: missing fractional digits");
  }

  if (peek() == 'e' || peek() == 'E') {
    numberStr += advance();
    if (peek() == '+' || peek() == '-') numberStr += advance();
    bool hasExpDigits = false;
    while (peek() >= '0' && peek() <= '9') { numberStr += advance(); hasExpDigits = true; }
    if (!hasExpDigits) throw std::runtime_error("Invalid number: missing exponent digits");
  }

  return JsonElement(JsonType::Number, numberStr);
}

JsonElement JsonParser::parseArray() {
  expect('[', "Expected '[' at the beginning of an array");
  JsonElement array(JsonType::Array);
  while (true) {
    skipWhitespace();
    if (peek() == ']') { advance(); break; }
    array.addChild(parseValue());
    skipWhitespace();
    if (peek() == ',') advance();
    else if (peek() != ']') throw std::runtime_error("Expected ',' or ']' in array");
  }
  return array;
}

JsonElement JsonParser::parseObject() {
  expect('{', "Expected '{' at the beginning of an object");
  JsonElement object(JsonType::Object);
  while (true) {
    skipWhitespace();
    if (peek() == '}') { advance(); break; }
    JsonElement key = parseString();
    skipWhitespace();
    expect(':', "Expected ':' after key in object");
    JsonElement value = parseValue();
    JsonElement member(JsonType::Object, key.stringValue);
    member.addChild(value);
    object.addChild(member);
    skipWhitespace();
    if (peek() == ',') advance();
    else if (peek() != '}') throw std::runtime_error("Expected ',' or '}' in object");
  }
  return object;
}

JsonElement JsonParser::parseValue() {
  skipWhitespace();
  if (isAtEnd()) throw std::runtime_error("Unexpected end of input");
  char c = peek();
  if (c == 'n') { expectString("null", "Expected 'null'"); return JsonElement(JsonType::Null); }
  if (c == 't') { expectString("true", "Expected 'true'"); return JsonElement(JsonType::Boolean, "true"); }
  if (c == 'f') { expectString("false", "Expected 'false'"); return JsonElement(JsonType::Boolean, "false"); }
  if (c == '"') return parseString();
  if (c == '-' || (c >= '0' && c <= '9')) return parseNumber();
  if (c == '[') return parseArray();
  if (c == '{') return parseObject();
  throw std::runtime_error(std::string("Unexpected character: ") + c);
}

JsonElement JsonParser::parse() {
  JsonElement root = parseValue();
  skipWhitespace();
  if (!isAtEnd()) throw std::runtime_error("Unexpected trailing characters after JSON value");
  return root;
}

bool JsonParser::validate() {
  try { parse(); return true; }
  catch (const std::exception&) { return false; }
}
