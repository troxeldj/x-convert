#pragma once

#include "tests.hpp"

#include <string>
#include <vector>

/// Paths consumed by the cross-format matrix; keep in sync with files under tests/test_data/json/.
inline std::vector<std::string> jsonMatrixFixturePaths() {
  return {
      fixtureRelPath("json/null.json"),
      fixtureRelPath("json/true.json"),
      fixtureRelPath("json/false.json"),
      fixtureRelPath("json/number.json"),
      fixtureRelPath("json/string.json"),
      fixtureRelPath("json/array.json"),
      fixtureRelPath("json/object.json"),
      fixtureRelPath("json/valid_for_validate.json"),
      fixtureRelPath("json/empty_object.json"),
      fixtureRelPath("json/empty_array.json"),
      fixtureRelPath("json/nested.json"),
      fixtureRelPath("json/number_zero.json"),
      fixtureRelPath("json/number_negative_exp.json"),
      fixtureRelPath("json/unicode_escape.json"),
  };
}
