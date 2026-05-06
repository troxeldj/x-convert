#pragma once

#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

template <typename Self, typename TypeEnum>
class Element {
public:
  TypeEnum type;
  std::string stringValue;
  std::vector<Self> children;

  Element() = default;
  explicit Element(TypeEnum t) : type(t) {}
  Element(TypeEnum t, std::string value) : type(t), stringValue(std::move(value)) {}

  void addChild(const Self& child) { children.push_back(child); }

  Self& operator[](std::size_t i) {
    if (i >= children.size()) throw std::out_of_range("Index out of range");
    return children[i];
  }

  Self& getChild(std::size_t i) { return (*this)[i]; }

  const std::string& getStringValue() const { return stringValue; }
  TypeEnum getType() const { return type; }
};
