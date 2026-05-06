#include "ini_parser.hpp"
#include "ini_encoding.hpp"

#include "../json_parser/json_parser.hpp"

#include <algorithm>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

std::string escapeIniQuoted(const std::string& s) {
  std::string out;
  out.reserve(s.size() + 4);
  for (char c : s) {
    if (c == '\\') out += "\\\\";
    else if (c == '"')
      out += "\\\"";
    else if (c == '\n')
      out += "\\n";
    else if (c == '\r')
      out += "\\r";
    else if (c == '\t')
      out += "\\t";
    else
      out += c;
  }
  return out;
}

std::string scalarToIniValue(const JsonElement& v) {
  switch (v.getType()) {
    case JsonType::Null:
      return "null";
    case JsonType::Boolean:
      return v.asBoolean() ? "true" : "false";
    case JsonType::Number:
      return v.getStringValue();
    case JsonType::String: {
      const std::string& s = v.getStringValue();
      if (s.find_first_of("=#;\r\n") != std::string::npos || s.find(' ') != std::string::npos || s.empty()) {
        return "\"" + escapeIniQuoted(s) + "\"";
      }
      return s;
    }
    default:
      throw std::runtime_error("INI format: expected scalar value inside section");
  }
}

bool sectionScalarsOnly(const JsonElement& secBody) {
  if (!secBody.isObject()) return false;
  for (const JsonElement& m : secBody.children) {
    const JsonElement& val = m.children[0];
    if (val.isObject() || val.isArray()) return false;
  }
  return true;
}

bool jsonFitsNativeIni(const JsonElement& j) {
  if (!j.isObject()) return false;
  for (const JsonElement& mem : j.children) {
    if (mem.getStringValue() == kIniJsonEnvelopeSection) return false;
    const JsonElement& body = mem.children[0];
    if (!body.isObject()) return false;
    if (!sectionScalarsOnly(body)) return false;
  }
  return true;
}

void appendSection(std::string& out, bool& needNl, const std::string& name, const JsonElement& body,
                   const FormatEmitOptions& emitOpts) {
  if (!needNl)
    needNl = true;
  else
    out += '\n';
  out += '[';
  out += name;
  out += "]\n";
  std::vector<std::size_t> order(body.children.size());
  std::iota(order.begin(), order.end(), 0);
  if (emitOpts.sortObjectKeys) {
    std::sort(order.begin(), order.end(), [&body](std::size_t a, std::size_t b) {
      return body.children[a].getStringValue() < body.children[b].getStringValue();
    });
  }
  bool first = true;
  for (std::size_t ix : order) {
    const JsonElement& entry = body.children[ix];
    if (!first) out += '\n';
    first = false;
    out += entry.getStringValue();
    out += '=';
    out += scalarToIniValue(entry.children[0]);
  }
}

}  // namespace

std::string formatIniFromJson(const JsonElement& root, std::size_t, const FormatEmitOptions& emitOpts) {
  if (!jsonFitsNativeIni(root)) {
    const std::string payload = formatJsonCompact(root);
    std::string out = "[";
    out += kIniJsonEnvelopeSection;
    out += "]\n";
    out += kIniJsonB64Key;
    out += '=';
    out += ini_encoding::base64Encode(payload);
    out += '\n';
    return out;
  }

  std::string out;
  bool needNl = false;

  for (const JsonElement& mem : root.children) {
    if (mem.getStringValue() == kIniDefaultSection) {
      const JsonElement& body = mem.children[0];
      std::vector<std::size_t> order(body.children.size());
      std::iota(order.begin(), order.end(), 0);
      if (emitOpts.sortObjectKeys) {
        std::sort(order.begin(), order.end(), [&body](std::size_t a, std::size_t b) {
          return body.children[a].getStringValue() < body.children[b].getStringValue();
        });
      }
      for (std::size_t ix : order) {
        const JsonElement& entry = body.children[ix];
        if (needNl)
          out += '\n';
        else
          needNl = true;
        out += entry.getStringValue();
        out += '=';
        out += scalarToIniValue(entry.children[0]);
      }
    }
  }

  for (const JsonElement& mem : root.children) {
    const std::string& name = mem.getStringValue();
    if (name == kIniDefaultSection) continue;
    appendSection(out, needNl, name, mem.children[0], emitOpts);
  }

  return out;
}
