#pragma once

#include <cstddef>

/// Options for `FormatHandler::renderFromJson` / `pretty` (indent, key order).
struct FormatEmitOptions {
  /// Spaces inserted per indentation level (JSON/XML/YAML block pretty-print).
  std::size_t indentStep = 2;
  /// When true, object/mapping/table keys are sorted lexicographically for stable output (JSON, YAML block, TOML dotted keys).
  bool sortObjectKeys = false;
};
