#pragma once

#include "../element.hpp"
#include "../format_emit_options.hpp"
#include "../lexer.hpp"

#include <cstddef>
#include <string>
#include <unordered_map>

enum class XMLType {
  OpenTag,
  CloseTag,
  SelfClosingTag,
  Text,
};

class XMLElement : public Element<XMLElement, XMLType> {
public:
  std::string name;
  std::unordered_map<std::string, std::string> attributes;

  XMLElement() = default;
  explicit XMLElement(XMLType t) : Element(t) {}
  XMLElement(XMLType t, std::string name,
             std::unordered_map<std::string, std::string> attrs = {})
      : Element(t), name(std::move(name)), attributes(std::move(attrs)) {}

  bool isText() const { return type == XMLType::Text; }
  bool isOpenTag() const { return type == XMLType::OpenTag; }
  bool isCloseTag() const { return type == XMLType::CloseTag; }
  bool isSelfClosingTag() const { return type == XMLType::SelfClosingTag; }

  // For XML text nodes, the inherited `stringValue` stores the text body.
  // `getText()` is kept as a domain-specific alias.
  const std::string& getText() const { return stringValue; }
  const std::string& getName() const { return name; }
  const std::vector<XMLElement>& getChildren() const { return children; }
  const std::unordered_map<std::string, std::string>& getAttributes() const { return attributes; }

  using Element::operator[];
  XMLElement& operator[](const std::string& childName);
};

std::string escapeXmlString(const std::string& value);
std::string formatXmlElement(const XMLElement& element, std::size_t depth = 0,
                             const FormatEmitOptions& emitOpts = FormatEmitOptions{});

class XMLParser : public Lexer {
private:
  void skipIgnored();
  std::string parseName();
  std::string parseAttributeValue();
  std::unordered_map<std::string, std::string> parseAttributes();
  std::string parseText();
  XMLElement parseElement();

public:
  explicit XMLParser(const std::string& xmlString) : Lexer(xmlString) {}

  XMLElement parse();
};
