#include "xml_parser_tests.hpp"

#include "../tests.hpp"
#include "../../src/xml_parser/xml_parser.hpp"

#include <stdexcept>
#include <string>

namespace {
void testParseNestedElements() {
  XMLParser parser("<root><child id=\"1\">hello</child><empty/></root>");
  XMLElement root = parser.parse();
  if (!root.isOpenTag() || root.getName() != "root") throw std::runtime_error("Expected root element");
  if (root.children.size() != 2) throw std::runtime_error("Expected two child elements");

  const XMLElement& child = root.children[0];
  if (!child.isOpenTag() || child.getName() != "child") throw std::runtime_error("Expected child element");
  if (child.attributes.at("id") != "1") throw std::runtime_error("Expected child id attribute");
  if (child.children.size() != 1 || !child.children[0].isText() || child.children[0].getText() != "hello") {
    throw std::runtime_error("Expected child text node");
  }

  const XMLElement& empty = root.children[1];
  if (!empty.isSelfClosingTag() || empty.getName() != "empty") throw std::runtime_error("Expected empty self-closing tag");
}

void testParseDeclarationAndEntities() {
  XMLParser parser("<?xml version=\"1.0\"?><note lang=\"en\">A &amp; B</note>");
  XMLElement root = parser.parse();
  if (!root.isOpenTag() || root.getName() != "note") throw std::runtime_error("Expected note root");
  if (root.attributes.at("lang") != "en") throw std::runtime_error("Expected lang attribute");
  if (root.children.size() != 1 || root.children[0].getText() != "A & B") throw std::runtime_error("Expected decoded text");
}

void testParseNumericEntities() {
  XMLParser parser("<root>A&#65;&#x42;</root>");
  XMLElement root = parser.parse();
  if (root.children.size() != 1 || root.children[0].getText() != "AAB") {
    throw std::runtime_error("Expected decimal and hex numeric entities");
  }
}

void testParseWithLeadingAndTrailingWhitespace() {
  XMLParser parser(padWithWhitespace("<root><item>ok</item></root>"));
  XMLElement root = parser.parse();
  if (!root.isOpenTag() || root.getName() != "root" || root.children.size() != 1) {
    throw std::runtime_error("Expected root with whitespace padding");
  }
}

void testParseSelfClosingWithWhitespace() {
  XMLParser parser(padWithWhitespace("<empty/>"));
  XMLElement root = parser.parse();
  if (!root.isSelfClosingTag() || root.getName() != "empty") throw std::runtime_error("Expected padded self-closing tag");
}

void testValidateFailureOnMismatchedTags() {
  XMLParser parser("<root><child></root>");
  bool threw = false;
  try { (void)parser.parse(); } catch (const std::exception&) { threw = true; }
  if (!threw) throw std::runtime_error("Expected mismatched tags to throw");
}

void testParseDeepTreeAndSiblingBranches() {
  XMLParser parser("<a><b><c>t</c></b><b id=\"2\"><d/></b></a>");
  XMLElement root = parser.parse();
  if (!root.isOpenTag() || root.getName() != "a" || root.children.size() != 2) {
    throw std::runtime_error("Expected root with two b children");
  }
  if (!root.children[0].isOpenTag() || root.children[0].getName() != "b") throw std::runtime_error("Expected first b");
  if (root.children[0].children.size() != 1 || !root.children[0].children[0].isOpenTag() ||
      root.children[0].children[0].getName() != "c") {
    throw std::runtime_error("Expected b/c subtree");
  }
  const XMLElement& b2 = root.children[1];
  if (!b2.isOpenTag() || b2.getName() != "b" || b2.attributes.at("id") != "2") throw std::runtime_error("Expected second b with id");
  if (b2.children.size() != 1 || !b2.children[0].isSelfClosingTag() || b2.children[0].getName() != "d") {
    throw std::runtime_error("Expected self-closing d under second b");
  }
}

void testParseQuoteAndApostropheEntities() {
  XMLParser parser("<msg>Say &quot;hi&quot; &apos;there&apos;</msg>");
  XMLElement root = parser.parse();
  if (root.children.size() != 1 || !root.children[0].isText()) throw std::runtime_error("Expected single text child");
  if (root.children[0].getText() != "Say \"hi\" 'there'") throw std::runtime_error("Expected decoded quotes");
}

void testParseLtAndGtEntities() {
  XMLParser parser("<msg>&lt;tag&gt;</msg>");
  XMLElement root = parser.parse();
  if (root.children.size() != 1 || root.children[0].getText() != "<tag>") {
    throw std::runtime_error("Expected &lt; and &gt; entities to decode");
  }
}

void testParseCommentAndProcessingInstruction() {
  XMLParser parser("<?xml version=\"1.0\"?><?cfg x=\"1\"?><root><!--note--><v>ok</v></root>");
  XMLElement root = parser.parse();
  if (!root.isOpenTag() || root.getName() != "root") throw std::runtime_error("Expected root element");
  if (root.children.size() != 1 || !root.children[0].isOpenTag() || root.children[0].getName() != "v") {
    throw std::runtime_error("Expected comment/PI skipped and v child parsed");
  }
}

void testParseSingleQuotedAttribute() {
  XMLParser parser("<root a='one'><x/></root>");
  XMLElement root = parser.parse();
  if (root.attributes.at("a") != "one") throw std::runtime_error("Expected single-quoted attribute");
}

void expectXmlParseThrow(const std::string& xml, const char* message) {
  bool threw = false;
  try {
    (void)XMLParser(xml).parse();
  } catch (const std::exception&) { threw = true; }
  if (!threw) throw std::runtime_error(message);
}

void testParseThrowsUnclosedElement() {
  expectXmlParseThrow("<root><only>", "Expected unclosed element to throw");
}

void testParseThrowsTrailingGarbage() {
  expectXmlParseThrow("<root></root></root>", "Expected extra closing tag document to throw");
}

void testParseThrowsUnterminatedEntityAndBadAttributes() {
  expectXmlParseThrow("<root>&#x3</root>", "Expected unterminated numeric entity to throw");
  expectXmlParseThrow("<root><n a=1/></root>", "Expected unquoted XML attribute value to throw");
  expectXmlParseThrow("<root><n a/></root>", "Expected malformed XML attribute syntax to throw");
}
}

int runXmlParserTests() {
  return runSuite({
    {"XmlParseNestedElements", testParseNestedElements},
    {"XmlParseDeclarationAndEntities", testParseDeclarationAndEntities},
    {"XmlParseNumericEntities", testParseNumericEntities},
    {"XmlParseWithLeadingAndTrailingWhitespace", testParseWithLeadingAndTrailingWhitespace},
    {"XmlParseSelfClosingWithWhitespace", testParseSelfClosingWithWhitespace},
    {"XmlValidateFailureOnMismatchedTags", testValidateFailureOnMismatchedTags},
    {"XmlParseDeepTreeAndSiblingBranches", testParseDeepTreeAndSiblingBranches},
    {"XmlParseQuoteAndApostropheEntities", testParseQuoteAndApostropheEntities},
    {"XmlParseLtAndGtEntities", testParseLtAndGtEntities},
    {"XmlParseCommentAndProcessingInstruction", testParseCommentAndProcessingInstruction},
    {"XmlParseSingleQuotedAttribute", testParseSingleQuotedAttribute},
    {"XmlParseThrowsUnclosedElement", testParseThrowsUnclosedElement},
    {"XmlParseThrowsTrailingGarbage", testParseThrowsTrailingGarbage},
    {"XmlParseThrowsUnterminatedEntityAndBadAttributes", testParseThrowsUnterminatedEntityAndBadAttributes},
  });
}
