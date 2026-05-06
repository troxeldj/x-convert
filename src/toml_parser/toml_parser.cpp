// --- TOML parsing (TomlParser + TomlElement accessors; emission lives in toml_emit.cpp) ---

#include "toml_parser.hpp"

#include "../json_parser/json_parser.hpp"
#include "../string_utils.hpp"

#include <cctype>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace {

std::string stripUnderscores(std::string s) {
  std::string out;
  out.reserve(s.size());
  for (char c : s) {
    if (c != '_') out += c;
  }
  return out;
}

}  // namespace

TomlElement& TomlElement::operator[](const std::string& key) {
  if (type != TomlType::Mapping) throw std::runtime_error("Not a mapping");
  for (TomlElement& child : children) {
    if (child.type == TomlType::Mapping && child.stringValue == key && !child.children.empty()) return child.children[0];
  }
  throw std::runtime_error("Key not found: " + key);
}

bool TomlElement::asBool() const {
  if (type != TomlType::Bool) throw std::runtime_error("Not a bool");
  return stringValue == "true";
}

int TomlElement::asInt() const {
  if (type != TomlType::Int) throw std::runtime_error("Not an int");
  try {
    return std::stoi(stringValue);
  } catch (const std::exception&) {
    throw std::runtime_error("Value is not an int: " + stringValue);
  }
}

double TomlElement::asFloat() const {
  if (type != TomlType::Float) throw std::runtime_error("Not a float");
  try {
    return std::stod(stringValue);
  } catch (const std::exception&) {
    throw std::runtime_error("Value is not a float: " + stringValue);
  }
}

void TomlParser::skipCommentsAndSpace() {
  while (!isAtEnd()) {
    skipWhitespace();
    if (match('#')) {
      while (!isAtEnd() && peek() != '\n' && peek() != '\r') advance();
      continue;
    }
    break;
  }
}

bool TomlParser::isBareChar(char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
}

std::string TomlParser::parseBareSegment() {
  std::string s;
  while (!isAtEnd() && isBareChar(peek())) s += advance();
  if (s.empty()) throw std::runtime_error("Expected bare key segment");
  return s;
}

std::string TomlParser::parseBasicString(char delim) {
  expect(delim, "Expected opening string delimiter");
  std::string result;
  while (!isAtEnd() && peek() != delim) {
    if (peek() == '\\') {
      advance();
      if (isAtEnd()) throw std::runtime_error("Unterminated escape in TOML string");
      char e = advance();
      switch (e) {
        case '"':
        case '\\':
          result += e;
          break;
        case 'b':
          result += '\b';
          break;
        case 't':
          result += '\t';
          break;
        case 'n':
          result += '\n';
          break;
        case 'r':
          result += '\r';
          break;
        case 'f':
          result += '\f';
          break;
        case 'u': {
          if (index + 4 > source.size()) throw std::runtime_error("Invalid \\u in TOML string");
          unsigned int codepoint = 0;
          for (int i = 0; i < 4; ++i) {
            char h = advance();
            codepoint <<= 4;
            if (h >= '0' && h <= '9')
              codepoint |= static_cast<unsigned int>(h - '0');
            else if (h >= 'a' && h <= 'f')
              codepoint |= static_cast<unsigned int>(h - 'a' + 10);
            else if (h >= 'A' && h <= 'F')
              codepoint |= static_cast<unsigned int>(h - 'A' + 10);
            else
              throw std::runtime_error("Invalid hex in \\u escape");
          }
          appendUtf8(result, codepoint);
          break;
        }
        default:
          throw std::runtime_error("Invalid TOML escape sequence");
      }
    } else {
      result += advance();
    }
  }
  expect(delim, "Unterminated TOML string");
  return result;
}

std::string TomlParser::parseLiteralString() {
  expect('\'', "Expected literal string");
  std::string result;
  while (!isAtEnd() && peek() != '\'') result += advance();
  expect('\'', "Unterminated literal string");
  return result;
}

std::vector<std::string> TomlParser::parseKeySegments() {
  std::vector<std::string> parts;
  while (true) {
    skipWhitespace();
    if (peek() == '"')
      parts.push_back(parseBasicString('"'));
    else
      parts.push_back(parseBareSegment());
    skipWhitespace();
    if (peek() == '.') {
      advance();
      continue;
    }
    break;
  }
  if (parts.empty()) throw std::runtime_error("Expected key");
  return parts;
}

TomlElement TomlParser::parseNumberToken() {
  const size_t start = index;
  if (peek() == '+' || peek() == '-') advance();
  if (peek() == '0' && index + 1 < source.size()) {
    char x = source[index + 1];
    if (x == 'x' || x == 'X') {
      index += 2;
      const size_t hstart = index;
      while (!isAtEnd() && std::isxdigit(static_cast<unsigned char>(peek()))) advance();
      if (index == hstart) throw std::runtime_error("Expected hex digits");
      std::string hex = stripUnderscores(source.substr(hstart, index - hstart));
      unsigned long v = std::stoul(hex, nullptr, 16);
      if (v > static_cast<unsigned long>(std::numeric_limits<int>::max())) throw std::runtime_error("Hex integer too large");
      const bool neg = source[start] == '-';
      const int iv = static_cast<int>(v);
      return TomlElement(TomlType::Int, std::to_string(neg ? -iv : iv));
    }
  }
  index = start;
  if (peek() == '+' || peek() == '-') advance();
  while (!isAtEnd() && ((peek() >= '0' && peek() <= '9') || peek() == '_')) advance();
  bool isFloat = false;
  if (peek() == '.') {
    isFloat = true;
    advance();
    while (!isAtEnd() && ((peek() >= '0' && peek() <= '9') || peek() == '_')) advance();
  }
  if (peek() == 'e' || peek() == 'E') {
    isFloat = true;
    advance();
    if (peek() == '+' || peek() == '-') advance();
    while (!isAtEnd() && ((peek() >= '0' && peek() <= '9') || peek() == '_')) advance();
  }
  std::string raw = source.substr(start, index - start);
  std::string num = stripUnderscores(raw);
  if (num == "inf" || num == "+inf" || num == "-inf" || num == "nan" || num == "+nan" || num == "-nan") {
    double v = std::numeric_limits<double>::infinity();
    if (!num.empty() && num[0] == '-') v = -v;
    if (num.find("nan") != std::string::npos) v = std::nan("");
    return TomlElement(TomlType::Float, std::to_string(v));
  }
  if (isFloat) return TomlElement(TomlType::Float, num);
  return TomlElement(TomlType::Int, num);
}

TomlElement TomlParser::parseArray() {
  expect('[', "Expected '['");
  TomlElement arr(TomlType::Sequence);
  while (true) {
    skipCommentsAndSpace();
    if (peek() == ']') {
      advance();
      break;
    }
    arr.addChild(parseValue());
    skipCommentsAndSpace();
    if (peek() == ',') {
      advance();
      continue;
    }
    if (peek() == ']') continue;
    throw std::runtime_error("Expected ',' or ']' in TOML array");
  }
  return arr;
}

TomlElement TomlParser::parseInlineTable() {
  expect('{', "Expected '{'");
  TomlElement map(TomlType::Mapping);
  while (true) {
    skipCommentsAndSpace();
    if (peek() == '}') {
      advance();
      break;
    }
    std::vector<std::string> segs = parseKeySegments();
    skipCommentsAndSpace();
    expect('=', "Expected '=' in inline table");
    TomlElement val = parseValue();
    insertPath(&map, segs, val);
    skipCommentsAndSpace();
    if (peek() == ',') {
      advance();
      continue;
    }
    if (peek() == '}') continue;
    throw std::runtime_error("Expected ',' or '}' in inline table");
  }
  return map;
}

TomlElement TomlParser::parseValue() {
  skipCommentsAndSpace();
  if (isAtEnd()) throw std::runtime_error("Unexpected end of input in value");
  char c = peek();
  auto keywordBoundaryOk = [this] {
    if (isAtEnd()) return true;
    const char p = peek();
    return !(std::isalnum(static_cast<unsigned char>(p)) || p == '_');
  };
  if (c == '"') return TomlElement(TomlType::String, parseBasicString('"'));
  if (c == '\'') return TomlElement(TomlType::String, parseLiteralString());
  if (c == '[') return parseArray();
  if (c == '{') return parseInlineTable();
  if (matchString("true")) {
    if (!keywordBoundaryOk()) throw std::runtime_error("Invalid boolean token");
    return TomlElement(TomlType::Bool, "true");
  }
  if (matchString("false")) {
    if (!keywordBoundaryOk()) throw std::runtime_error("Invalid boolean token");
    return TomlElement(TomlType::Bool, "false");
  }
  if (matchString("null")) {
    if (!keywordBoundaryOk()) throw std::runtime_error("Invalid null token");
    return TomlElement(TomlType::Null);
  }
  if (c == '-' || c == '+' || (c >= '0' && c <= '9')) return parseNumberToken();
  throw std::runtime_error(std::string("Unexpected character in TOML value: ") + c);
}

TomlElement* TomlParser::findMappingValue(TomlElement* map, const std::string& key) {
  for (TomlElement& ch : map->children) {
    if (ch.type == TomlType::Mapping && ch.stringValue == key && !ch.children.empty()) return &ch.children[0];
  }
  return nullptr;
}

void TomlParser::insertPath(TomlElement* map, const std::vector<std::string>& path, const TomlElement& value) {
  TomlElement* cur = map;
  for (size_t i = 0; i + 1 < path.size(); ++i) {
    TomlElement* slot = findMappingValue(cur, path[i]);
    if (!slot) {
      TomlElement nested(TomlType::Mapping);
      TomlElement wrap(TomlType::Mapping, path[i]);
      wrap.addChild(nested);
      cur->addChild(wrap);
      cur = &cur->children.back().children[0];
    } else {
      if (!slot->isMapping()) throw std::runtime_error("Cannot extend non-table key: " + path[i]);
      cur = slot;
    }
  }
  const std::string& leaf = path.back();
  TomlElement* existing = findMappingValue(cur, leaf);
  if (existing) {
    *existing = value;
    return;
  }
  TomlElement wrap(TomlType::Mapping, leaf);
  TomlElement copy = value;
  wrap.addChild(copy);
  cur->addChild(wrap);
}

TomlElement* TomlParser::navigateMapping(TomlElement& root, const std::vector<std::string>& path) {
  TomlElement* cur = &root;
  for (const std::string& seg : path) {
    TomlElement* slot = findMappingValue(cur, seg);
    if (!slot) {
      TomlElement nested(TomlType::Mapping);
      TomlElement wrap(TomlType::Mapping, seg);
      wrap.addChild(nested);
      cur->addChild(wrap);
      cur = &cur->children.back().children[0];
    } else {
      if (!slot->isMapping()) throw std::runtime_error("Table header conflicts with existing key: " + seg);
      cur = slot;
    }
  }
  return cur;
}

TomlElement* TomlParser::navigateArrayOfTables(TomlElement& root, const std::vector<std::string>& path) {
  if (path.empty()) throw std::runtime_error("Empty array-of-tables path");
  TomlElement* cur = &root;
  for (size_t i = 0; i + 1 < path.size(); ++i) {
    TomlElement* slot = findMappingValue(cur, path[i]);
    if (!slot) {
      TomlElement nested(TomlType::Mapping);
      TomlElement wrap(TomlType::Mapping, path[i]);
      wrap.addChild(nested);
      cur->addChild(wrap);
      cur = &cur->children.back().children[0];
    } else {
      if (!slot->isMapping()) throw std::runtime_error("Invalid path in [[ ]] header");
      cur = slot;
    }
  }
  const std::string& leaf = path.back();
  TomlElement* slot = findMappingValue(cur, leaf);
  if (!slot) {
    TomlElement seq(TomlType::Sequence);
    TomlElement wrap(TomlType::Mapping, leaf);
    wrap.addChild(seq);
    cur->addChild(wrap);
    slot = &cur->children.back().children[0];
  } else {
    if (!slot->isSequence()) throw std::runtime_error("[[ ]] conflicts with existing key");
  }
  TomlElement row(TomlType::Mapping);
  slot->addChild(row);
  return &slot->children.back();
}

void TomlParser::parseLineOrHeader(TomlElement& root, TomlElement*& current) {
  skipCommentsAndSpace();
  if (isAtEnd()) return;
  if (peek() == '[') {
    advance();
    bool array = match('[');
    std::vector<std::string> path = parseKeySegments();
    skipWhitespace();
    if (array) {
      expect(']', "Expected ']]'");
      expect(']', "Expected ']]'");
    } else {
      expect(']', "Expected ']'");
    }
    if (path.empty()) throw std::runtime_error("Empty table header");
    if (array)
      current = navigateArrayOfTables(root, path);
    else
      current = navigateMapping(root, path);
    return;
  }
  std::vector<std::string> segs = parseKeySegments();
  skipWhitespace();
  expect('=', "Expected '=' after TOML key");
  TomlElement val = parseValue();
  insertPath(current, segs, val);
}

TomlElement TomlParser::parseDocument() {
  skipCommentsAndSpace();
  if (isAtEnd()) return TomlElement(TomlType::Mapping);

  const size_t save = index;
  try {
    TomlElement v = parseValue();
    skipCommentsAndSpace();
    if (isAtEnd()) return v;
  } catch (const std::exception&) {
  }
  index = save;

  TomlElement root(TomlType::Mapping);
  TomlElement* current = &root;
  skipCommentsAndSpace();
  while (!isAtEnd()) {
    parseLineOrHeader(root, current);
    skipCommentsAndSpace();
  }
  return root;
}

bool TomlParser::validate() {
  try {
    parseDocument();
    return true;
  } catch (const std::exception&) {
    return false;
  }
}
