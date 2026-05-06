#pragma once

#include <cstddef>
#include <stdexcept>
#include <string>

namespace ini_encoding {

inline std::string base64Encode(const std::string& raw) {
  static const char table[] =
      "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  std::string out;
  out.reserve(((raw.size() + 2) / 3) * 4);
  unsigned int buf = 0;
  int bits = 0;
  for (unsigned char c : raw) {
    buf = (buf << 8) | c;
    bits += 8;
    while (bits >= 6) {
      bits -= 6;
      out += table[(buf >> bits) & 0x3F];
    }
  }
  if (bits > 0) out += table[(buf << (6 - bits)) & 0x3F];
  while (out.size() % 4) out += '=';
  return out;
}

inline int fromBase64Char(unsigned char c) {
  if (c >= 'A' && c <= 'Z') return c - 'A';
  if (c >= 'a' && c <= 'z') return c - 'a' + 26;
  if (c >= '0' && c <= '9') return c - '0' + 52;
  if (c == '+') return 62;
  if (c == '/') return 63;
  return -1;
}

inline std::string base64Decode(const std::string& b64in) {
  std::string in;
  in.reserve(b64in.size());
  for (char c : b64in) {
    if (c == ' ' || c == '\t' || c == '\n' || c == '\r') continue;
    in += c;
  }
  std::string out;
  unsigned int buf = 0;
  int bits = 0;
  for (char ch : in) {
    if (ch == '=') break;
    int v = fromBase64Char(static_cast<unsigned char>(ch));
    if (v < 0) throw std::runtime_error("Invalid base64 character");
    buf = (buf << 6) | static_cast<unsigned int>(v);
    bits += 6;
    if (bits >= 8) {
      bits -= 8;
      out += static_cast<char>((buf >> bits) & 0xFF);
    }
  }
  return out;
}

}  // namespace ini_encoding
