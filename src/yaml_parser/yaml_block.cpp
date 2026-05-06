#include "yaml_block.hpp"

#include "yaml_detail.hpp"

#include "../json_parser/json_parser.hpp"

#include <stdexcept>
#include <string>
#include <vector>

namespace {

using yaml_detail::isPlainKeyToken;
using yaml_detail::stripInlineComment;
using yaml_detail::trimSpaces;

struct Line {
  std::size_t indent = 0;
  std::string body;
};

std::vector<Line> collectLines(const std::string& src) {
  std::vector<Line> out;
  std::size_t pos = 0;
  if (src.size() >= 3 && static_cast<unsigned char>(src[0]) == 0xEF && static_cast<unsigned char>(src[1]) == 0xBB &&
      static_cast<unsigned char>(src[2]) == 0xBF)
    pos = 3;
  while (pos < src.size()) {
    std::size_t nl = src.find('\n', pos);
    std::string line = nl == std::string::npos ? src.substr(pos) : src.substr(pos, nl - pos);
    pos = nl == std::string::npos ? src.size() : nl + 1;
    if (!line.empty() && line.back() == '\r') line.pop_back();

    std::size_t sp = 0;
    while (sp < line.size() && line[sp] == ' ') ++sp;
    if (sp < line.size() && line[sp] == '\t')
      throw std::runtime_error("YAML block: tabs are not allowed in indentation");

    std::string rawBody = sp < line.size() ? line.substr(sp) : "";
    std::string body = trimSpaces(stripInlineComment(rawBody));
    if (body.empty()) continue;
    if (body == "---" || body == "...") continue;
    out.push_back({sp, body});
  }
  return out;
}

std::string parseDoubleQuotedKeyContent(const std::string& body, std::size_t& pos) {
  if (pos >= body.size() || body[pos] != '"') throw std::runtime_error("YAML block: expected quoted key");
  ++pos;
  std::string result;
  while (pos < body.size() && body[pos] != '"') {
    if (body[pos] == '\\') {
      ++pos;
      if (pos >= body.size()) throw std::runtime_error("YAML block: truncated escape in key");
      char escaped = body[pos++];
      switch (escaped) {
        case '"': result += '"'; break;
        case '\\': result += '\\'; break;
        case '/': result += '/'; break;
        case 'b': result += '\b'; break;
        case 'f': result += '\f'; break;
        case 'n': result += '\n'; break;
        case 'r': result += '\r'; break;
        case 't': result += '\t'; break;
        default: throw std::runtime_error("YAML block: invalid escape in key");
      }
    } else {
      result += body[pos++];
    }
  }
  if (pos >= body.size() || body[pos] != '"') throw std::runtime_error("YAML block: unterminated quoted key");
  ++pos;
  return result;
}

bool splitMappingLine(const std::string& body, std::string& keyOut, std::string& valueTailOut) {
  std::size_t pos = 0;
  while (pos < body.size() && (body[pos] == ' ' || body[pos] == '\t')) ++pos;
  if (pos >= body.size()) return false;

  std::string key;
  if (body[pos] == '"') {
    key = parseDoubleQuotedKeyContent(body, pos);
    while (pos < body.size() && (body[pos] == ' ' || body[pos] == '\t')) ++pos;
    if (pos >= body.size() || body[pos] != ':') throw std::runtime_error("YAML block: expected ':' after quoted key");
    ++pos;
    valueTailOut = trimSpaces(body.substr(pos));
    keyOut = std::move(key);
    return true;
  }

  std::size_t colonPos = std::string::npos;
  bool inStr = false;
  bool esc = false;
  for (std::size_t i = pos; i < body.size(); ++i) {
    char c = body[i];
    if (esc) {
      esc = false;
      continue;
    }
    if (inStr) {
      if (c == '\\')
        esc = true;
      else if (c == '"')
        inStr = false;
      continue;
    }
    if (c == '"')
      inStr = true;
    else if (c == ':') {
      colonPos = i;
      break;
    }
  }
  if (colonPos == std::string::npos) return false;
  key = trimSpaces(body.substr(pos, colonPos - pos));
  if (key.empty()) throw std::runtime_error("YAML block: empty mapping key");
  if (!isPlainKeyToken(key)) throw std::runtime_error("YAML block: invalid plain mapping key");
  valueTailOut = trimSpaces(body.substr(colonPos + 1));
  keyOut = std::move(key);
  return true;
}

YamlElement parseInlineValue(const std::string& rest) {
  const std::string t = trimSpaces(rest);
  if (t.empty()) throw std::runtime_error("YAML block: empty inline value");
  return YamlParser::parseFlowFragment(t);
}

YamlElement parseBlockNode(const std::vector<Line>& lines, std::size_t& i, std::size_t baseIndent);

YamlElement parseBlockSequence(const std::vector<Line>& lines, std::size_t& i, std::size_t baseIndent) {
  YamlElement seq(YamlType::Sequence);
  while (i < lines.size() && lines[i].indent == baseIndent) {
    const std::string& body = lines[i].body;
    if (body.empty() || body[0] != '-') throw std::runtime_error("YAML block: expected '-' for sequence entry");
    std::string rest = trimSpaces(body.substr(1));
    if (!rest.empty()) {
      seq.addChild(parseInlineValue(rest));
      ++i;
    } else {
      if (i + 1 >= lines.size() || lines[i + 1].indent <= baseIndent)
        throw std::runtime_error("YAML block: sequence entry needs nested content");
      const std::size_t nestedBase = lines[i + 1].indent;
      if (nestedBase <= baseIndent) throw std::runtime_error("YAML block: invalid nested indent under '-'");
      ++i;
      seq.addChild(parseBlockNode(lines, i, nestedBase));
    }
  }
  return seq;
}

YamlElement parseBlockMapping(const std::vector<Line>& lines, std::size_t& i, std::size_t baseIndent) {
  YamlElement mapping(YamlType::Mapping);
  while (i < lines.size() && lines[i].indent == baseIndent) {
    std::string key;
    std::string tail;
    if (!splitMappingLine(lines[i].body, key, tail))
      throw std::runtime_error("YAML block: expected mapping key");
    YamlElement val;
    if (!tail.empty()) {
      val = parseInlineValue(tail);
      ++i;
    } else {
      if (i + 1 >= lines.size() || lines[i + 1].indent <= baseIndent)
        throw std::runtime_error("YAML block: missing value for key");
      const std::size_t nestedBase = lines[i + 1].indent;
      if (nestedBase <= baseIndent) throw std::runtime_error("YAML block: invalid nested indent for key");
      ++i;
      val = parseBlockNode(lines, i, nestedBase);
    }
    YamlElement member(YamlType::Mapping, key);
    member.addChild(val);
    mapping.addChild(member);
  }
  return mapping;
}

YamlElement parseBlockNode(const std::vector<Line>& lines, std::size_t& i, std::size_t baseIndent) {
  if (i >= lines.size()) throw std::runtime_error("YAML block: unexpected end of input");
  if (lines[i].indent != baseIndent)
    throw std::runtime_error("YAML block: indent mismatch for nested content");
  const std::string& body = lines[i].body;
  if (!body.empty() && body[0] == '-') return parseBlockSequence(lines, i, baseIndent);
  std::string key;
  std::string tail;
  if (splitMappingLine(body, key, tail)) return parseBlockMapping(lines, i, baseIndent);
  YamlElement scalar = parseInlineValue(body);
  ++i;
  return scalar;
}

YamlElement parseBlockRoot(const std::vector<Line>& lines, std::size_t& i) {
  if (i >= lines.size()) throw std::runtime_error("YAML block: empty document");
  if (lines[i].indent != 0) throw std::runtime_error("YAML block: root content must start at column 0");
  YamlElement root = parseBlockNode(lines, i, 0);
  const bool composite = root.isMapping() || root.isSequence();
  if (!composite && i < lines.size())
    throw std::runtime_error("YAML block: unexpected extra lines after root scalar");
  return root;
}

}  // namespace

namespace yaml_block {

YamlElement parseDocument(const std::string& src) {
  std::vector<Line> lines = collectLines(src);
  std::size_t i = 0;
  YamlElement root = parseBlockRoot(lines, i);
  if (i < lines.size()) throw std::runtime_error("YAML block: unexpected content after root document");
  return root;
}

bool shouldRetryAsBlock(const std::string& src) {
  try {
    const std::vector<Line> lines = collectLines(src);
    if (lines.size() > 1) return true;
    if (lines.empty()) return false;
    const std::string& b = lines[0].body;
    if (!b.empty() && b[0] == '-') return true;
    if (b.find(':') != std::string::npos) {
      const unsigned char c0 = static_cast<unsigned char>(b[0]);
      if (c0 != '{' && c0 != '[') return true;
    }
    return false;
  } catch (...) {
    return false;
  }
}

}  // namespace yaml_block
