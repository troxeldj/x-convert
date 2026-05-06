#pragma once

#include "document.hpp"
#include "format_emit_options.hpp"

#include <functional>
#include <stdexcept>
#include <string>
#include <vector>

/// Handles one syntax: text ↔ CanonicalDocument (hub conversions use JsonElement only).
struct FormatHandler {
  std::string name;
  std::function<CanonicalDocument(const std::string&)> parseToJson;
  std::function<std::string(const CanonicalDocument&, const FormatEmitOptions&)> renderFromJson;
  std::function<std::string(const std::string&, const FormatEmitOptions&)> pretty;
};

class FormatRegistry {
private:
  std::vector<FormatHandler> handlers;

public:
  void registerFormat(FormatHandler handler);
  const FormatHandler* find(const std::string& name) const;
  bool contains(const std::string& name) const;
  std::vector<std::string> names() const;
};

FormatRegistry defaultRegistry();

/// Same conversion path as the CLI: canonical hub with optional identity pretty-print.
inline std::string convertFormats(const FormatRegistry& registry, const std::string& inputFormat,
                                  const std::string& outputFormat, const std::string& text,
                                  const FormatEmitOptions& emitOpts = FormatEmitOptions{}) {
  const FormatHandler* in = registry.find(inputFormat);
  const FormatHandler* out = registry.find(outputFormat);
  if (!in) throw std::runtime_error("Unsupported format: " + inputFormat);
  if (!out) throw std::runtime_error("Unsupported format: " + outputFormat);
  if (inputFormat == outputFormat) return in->pretty(text, emitOpts);
  return out->renderFromJson(in->parseToJson(text), emitOpts);
}
