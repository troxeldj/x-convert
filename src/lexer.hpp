#pragma once

#include <cstddef>
#include <string>

class Lexer {
protected:
  std::string source;
  std::size_t index = 0;

  static bool isWhitespace(char c);
  bool isAtEnd() const;
  char peek() const;
  char advance();
  bool match(char expected);
  bool expect(char expected, const std::string& message);
  bool matchString(const std::string& expected);
  bool expectString(const std::string& expected, const std::string& message);
  bool hasString(const std::string& expected) const;
  void skipWhitespace();

public:
  explicit Lexer(const std::string& src) : source(src) {}
};
