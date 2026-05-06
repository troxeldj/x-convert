#include "lexer.hpp"

#include <stdexcept>

bool Lexer::isWhitespace(char c) {
  return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

bool Lexer::isAtEnd() const { return index >= source.size(); }

char Lexer::peek() const { return isAtEnd() ? '\0' : source[index]; }

char Lexer::advance() { return isAtEnd() ? '\0' : source[index++]; }

bool Lexer::match(char expected) {
  if (isAtEnd() || source[index] != expected) return false;
  ++index;
  return true;
}

bool Lexer::expect(char expected, const std::string& message) {
  if (!match(expected)) throw std::runtime_error(message);
  return true;
}

bool Lexer::matchString(const std::string& expected) {
  if (source.compare(index, expected.size(), expected) != 0) return false;
  index += expected.size();
  return true;
}

bool Lexer::expectString(const std::string& expected, const std::string& message) {
  if (!matchString(expected)) throw std::runtime_error(message);
  return true;
}

bool Lexer::hasString(const std::string& expected) const {
  return source.compare(index, expected.size(), expected) == 0;
}

void Lexer::skipWhitespace() {
  while (!isAtEnd() && isWhitespace(peek())) ++index;
}
