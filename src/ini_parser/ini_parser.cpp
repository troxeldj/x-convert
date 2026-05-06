#include "ini_parser.hpp"
#include "ini_encoding.hpp"

#include "../json_parser/json_parser.hpp"

#include <cctype>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void trimInPlace(std::string& s) {
  while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) s.erase(s.begin());
  while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.pop_back();
}

std::vector<std::string> splitLines(const std::string& src) {
  std::vector<std::string> lines;
  std::string cur;
  for (char c : src) {
    if (c == '\r') continue;
    if (c == '\n') {
      lines.push_back(cur);
      cur.clear();
    } else
      cur += c;
  }
  lines.push_back(cur);
  return lines;
}

std::string unescapeIniQuoted(const std::string& s) {
  std::string out;
  for (size_t i = 0; i < s.size(); ++i) {
    if (s[i] == '\\' && i + 1 < s.size()) {
      char n = s[++i];
      if (n == 'n')
        out += '\n';
      else if (n == 'r')
        out += '\r';
      else if (n == 't')
        out += '\t';
      else if (n == '\\')
        out += '\\';
      else if (n == '"')
        out += '"';
      else
        out += n;
    } else
      out += s[i];
  }
  return out;
}

JsonElement scalarFromIniValue(const std::string& raw) {
  std::string v = raw;
  trimInPlace(v);
  if (v.size() >= 2 && v.front() == '"' && v.back() == '"') {
    return JsonElement(JsonType::String, unescapeIniQuoted(v.substr(1, v.size() - 2)));
  }
  try {
    return JsonParser(v).parse();
  } catch (const std::exception&) {
    return JsonElement(JsonType::String, v);
  }
}

void setSectionKey(JsonElement& secBody, const std::string& key, const JsonElement& val) {
  if (!secBody.isObject()) throw std::runtime_error("INI internal: section body must be object");
  for (JsonElement& m : secBody.children) {
    if (m.getStringValue() == key) {
      m.children.clear();
      m.addChild(val);
      return;
    }
  }
  JsonElement member(JsonType::Object, key);
  member.addChild(val);
  secBody.addChild(member);
}

JsonElement& ensureSection(JsonElement& root, const std::string& secName) {
  if (!root.isObject()) throw std::runtime_error("INI internal: root must be object");
  for (JsonElement& mem : root.children) {
    if (mem.getStringValue() == secName) return mem.children[0];
  }
  JsonElement body(JsonType::Object);
  JsonElement wrap(JsonType::Object, secName);
  wrap.addChild(body);
  root.addChild(wrap);
  return root.children.back().children[0];
}

JsonElement tryDecodeEmbedded(const JsonElement& root) {
  if (!root.isObject()) return root;
  const JsonElement* jsonSec = nullptr;
  for (const JsonElement& mem : root.children) {
    if (mem.getStringValue() == kIniJsonEnvelopeSection) {
      jsonSec = &mem;
      break;
    }
  }
  if (!jsonSec) return root;

  if (root.children.size() != 1)
    throw std::runtime_error("INI: [__json__] envelope must be the only section");

  const JsonElement& body = jsonSec->children[0];
  if (!body.isObject()) throw std::runtime_error("INI: invalid __json__ section");

  for (const JsonElement& e : body.children) {
    if (e.getStringValue() == kIniJsonB64Key) {
      const JsonElement& v = e.children[0];
      if (!v.isString()) throw std::runtime_error("INI: b64 value must be a string");
      const std::string dec = ini_encoding::base64Decode(v.getStringValue());
      return JsonParser(dec).parse();
    }
  }
  throw std::runtime_error("INI: missing b64= under [__json__]");
}

}  // namespace

JsonElement IniParser::parseDocument() {
  JsonElement root(JsonType::Object);
  std::string currentSection = kIniDefaultSection;

  const std::vector<std::string> lines = splitLines(source);
  for (std::string line : lines) {
    trimInPlace(line);
    if (line.empty()) continue;
    if (line[0] == '#' || line[0] == ';') continue;

    if (!line.empty() && line.front() == '[') {
      if (line.size() < 2 || line.back() != ']') throw std::runtime_error("INI: malformed section header");
      std::string name = line.substr(1, line.size() - 2);
      trimInPlace(name);
      if (name.empty()) throw std::runtime_error("INI: empty section name");
      currentSection = name;
      (void)ensureSection(root, currentSection);
      continue;
    }

    const std::size_t eq = line.find('=');
    if (eq == std::string::npos) throw std::runtime_error("INI: expected key=value");
    std::string key = line.substr(0, eq);
    std::string val = line.substr(eq + 1);
    trimInPlace(key);
    trimInPlace(val);
    if (key.empty()) throw std::runtime_error("INI: empty key");

    JsonElement& sec = ensureSection(root, currentSection);
    setSectionKey(sec, key, scalarFromIniValue(val));
  }

  return tryDecodeEmbedded(root);
}
