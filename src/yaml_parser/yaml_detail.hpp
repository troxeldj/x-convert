#pragma once

#include <cctype>
#include <string>

namespace yaml_detail {

inline std::string trimSpaces(const std::string& s) {
  std::size_t a = 0;
  std::size_t b = s.size();
  while (a < b && (s[a] == ' ' || s[a] == '\t')) ++a;
  while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t')) --b;
  return s.substr(a, b - a);
}

/// Strips `#` comments while respecting double-quoted substrings.
inline std::string stripInlineComment(const std::string& line) {
  bool inStr = false;
  bool esc = false;
  for (std::size_t i = 0; i < line.size(); ++i) {
    char c = line[i];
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
    else if (c == '#')
      return line.substr(0, i);
  }
  return line;
}

/// Valid plain (unquoted) mapping keys for tier-A block YAML.
inline bool isPlainKeyToken(const std::string& k) {
  if (k.empty()) return false;
  unsigned char c0 = static_cast<unsigned char>(k[0]);
  if (!(std::isalpha(c0) || k[0] == '_')) return false;
  for (std::size_t i = 1; i < k.size(); ++i) {
    unsigned char c = static_cast<unsigned char>(k[i]);
    if (std::isalnum(c) || k[i] == '_' || k[i] == '-') continue;
    return false;
  }
  return true;
}

}  // namespace yaml_detail
