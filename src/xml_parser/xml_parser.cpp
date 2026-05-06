#include "xml_parser.hpp"

#include "../string_utils.hpp"

#include <cctype>
#include <stdexcept>
#include <utility>

namespace {
bool isNameStart(char c) {
  unsigned char uc = static_cast<unsigned char>(c);
  return std::isalpha(uc) || c == '_' || c == ':';
}

bool isNameChar(char c) {
  unsigned char uc = static_cast<unsigned char>(c);
  return isNameStart(c) || std::isdigit(uc) || c == '-' || c == '.';
}

unsigned int parseNumericRef(const std::string& body) {
  if (body.empty()) throw std::runtime_error("Empty numeric XML entity");
  unsigned int codepoint = 0;
  if (body[0] == 'x' || body[0] == 'X') {
    if (body.size() < 2) throw std::runtime_error("Empty hex XML entity");
    for (size_t i = 1; i < body.size(); ++i) {
      char c = body[i];
      codepoint <<= 4;
      if (c >= '0' && c <= '9') codepoint |= static_cast<unsigned int>(c - '0');
      else if (c >= 'a' && c <= 'f') codepoint |= static_cast<unsigned int>(c - 'a' + 10);
      else if (c >= 'A' && c <= 'F') codepoint |= static_cast<unsigned int>(c - 'A' + 10);
      else throw std::runtime_error(std::string("Invalid hex digit in XML entity: ") + c);
    }
  } else {
    for (char c : body) {
      if (c < '0' || c > '9') throw std::runtime_error(std::string("Invalid digit in XML entity: ") + c);
      codepoint = codepoint * 10 + static_cast<unsigned int>(c - '0');
    }
  }
  return codepoint;
}

std::string decodeEntities(const std::string& value) {
  std::string decoded;
  decoded.reserve(value.size());
  for (size_t i = 0; i < value.size(); ++i) {
    if (value[i] != '&') { decoded += value[i]; continue; }
    if (value.compare(i, 4, "&lt;") == 0) { decoded += '<'; i += 3; }
    else if (value.compare(i, 4, "&gt;") == 0) { decoded += '>'; i += 3; }
    else if (value.compare(i, 5, "&amp;") == 0) { decoded += '&'; i += 4; }
    else if (value.compare(i, 6, "&quot;") == 0) { decoded += '"'; i += 5; }
    else if (value.compare(i, 6, "&apos;") == 0) { decoded += '\''; i += 5; }
    else if (i + 1 < value.size() && value[i + 1] == '#') {
      size_t end = value.find(';', i + 2);
      if (end == std::string::npos) throw std::runtime_error("Unterminated XML numeric entity");
      appendUtf8(decoded, parseNumericRef(value.substr(i + 2, end - i - 2)));
      i = end;
    }
    else throw std::runtime_error("Unsupported XML entity");
  }
  return decoded;
}
}

std::string escapeXmlString(const std::string& value) {
  std::string escaped;
  escaped.reserve(value.size());
  for (char c : value) {
    switch (c) {
      case '&': escaped += "&amp;"; break;
      case '<': escaped += "&lt;"; break;
      case '>': escaped += "&gt;"; break;
      case '"': escaped += "&quot;"; break;
      case '\'': escaped += "&apos;"; break;
      default: escaped += c; break;
    }
  }
  return escaped;
}

XMLElement& XMLElement::operator[](const std::string& childName) {
  for (XMLElement& child : children) {
    if (child.name == childName) return child;
  }
  throw std::out_of_range("Child with name '" + childName + "' not found");
}

std::string formatXmlElement(const XMLElement& element, std::size_t depth, const FormatEmitOptions& emitOpts) {
  if (element.isText()) return indentWithStep(depth, emitOpts.indentStep) + escapeXmlString(element.getText());

  std::string formatted = indentWithStep(depth, emitOpts.indentStep) + "<" + element.getName();
  for (const auto& attribute : element.getAttributes()) {
    formatted += " " + attribute.first + "=\"" + escapeXmlString(attribute.second) + "\"";
  }

  if (element.children.empty()) return formatted + "/>";
  if (element.children.size() == 1 && element.children[0].isText()) {
    return formatted + ">" + escapeXmlString(element.children[0].getText()) + "</" + element.getName() + ">";
  }

  formatted += ">\n";
  for (const XMLElement& child : element.children) {
    formatted += formatXmlElement(child, depth + 1, emitOpts) + "\n";
  }
  return formatted + indentWithStep(depth, emitOpts.indentStep) + "</" + element.getName() + ">";
}

void XMLParser::skipIgnored() {
  while (true) {
    skipWhitespace();
    if (hasString("<!--")) {
      index += 4;
      while (!isAtEnd() && !hasString("-->")) advance();
      if (isAtEnd()) throw std::runtime_error("Unterminated XML comment");
      index += 3;
      continue;
    }
    if (hasString("<?")) {
      index += 2;
      while (!isAtEnd() && !hasString("?>")) advance();
      if (isAtEnd()) throw std::runtime_error("Unterminated XML processing instruction");
      index += 2;
      continue;
    }
    break;
  }
}

std::string XMLParser::parseName() {
  if (isAtEnd() || !isNameStart(peek())) throw std::runtime_error("Expected XML name");
  std::string name;
  while (!isAtEnd() && isNameChar(peek())) name += advance();
  return name;
}

std::string XMLParser::parseAttributeValue() {
  char quote = peek();
  if (quote != '"' && quote != '\'') throw std::runtime_error("Expected quoted XML attribute value");
  advance();
  std::string value;
  while (!isAtEnd() && peek() != quote) value += advance();
  expect(quote, "Unterminated XML attribute value");
  return decodeEntities(value);
}

std::unordered_map<std::string, std::string> XMLParser::parseAttributes() {
  std::unordered_map<std::string, std::string> attributes;
  while (true) {
    skipWhitespace();
    if (isAtEnd() || peek() == '>' || peek() == '/') break;
    std::string key = parseName();
    skipWhitespace();
    expect('=', "Expected '=' after XML attribute name");
    skipWhitespace();
    attributes.emplace(std::move(key), parseAttributeValue());
  }
  return attributes;
}

std::string XMLParser::parseText() {
  std::string value;
  while (!isAtEnd() && peek() != '<') value += advance();
  return decodeEntities(value);
}

XMLElement XMLParser::parseElement() {
  expect('<', "Expected '<' at the beginning of an XML element");
  if (match('/')) throw std::runtime_error("Unexpected closing XML tag");

  std::string name = parseName();
  auto attributes = parseAttributes();
  if (match('/')) {
    expect('>', "Expected '>' after self-closing XML tag");
    return XMLElement(XMLType::SelfClosingTag, name, attributes);
  }

  expect('>', "Expected '>' after XML opening tag");
  XMLElement element(XMLType::OpenTag, name, attributes);

  while (true) {
    skipIgnored();
    if (isAtEnd()) throw std::runtime_error("Unexpected end of XML input");
    if (hasString("</")) {
      index += 2;
      std::string closingName = parseName();
      if (closingName != name) throw std::runtime_error("Mismatched XML closing tag: " + closingName);
      skipWhitespace();
      expect('>', "Expected '>' after XML closing tag");
      break;
    }
    if (peek() == '<') {
      element.addChild(parseElement());
    } else {
      std::string text = parseText();
      if (text.find_first_not_of(" \t\n\r") != std::string::npos) {
        XMLElement textNode(XMLType::Text);
        textNode.stringValue = std::move(text);
        element.addChild(textNode);
      }
    }
  }
  return element;
}

XMLElement XMLParser::parse() {
  skipIgnored();
  if (isAtEnd()) throw std::runtime_error("Unexpected end of XML input");
  XMLElement root = parseElement();
  skipIgnored();
  if (!isAtEnd()) throw std::runtime_error("Unexpected trailing characters after XML document");
  return root;
}
