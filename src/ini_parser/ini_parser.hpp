#pragma once

#include "../format_emit_options.hpp"
#include "../lexer.hpp"
#include "../json_parser/json_parser.hpp"

#include <cstddef>
#include <string>

/// Reserved section storing base64(minified JSON) for lossless hub round-trip.
inline constexpr const char* kIniJsonEnvelopeSection = "__json__";
inline constexpr const char* kIniJsonB64Key = "b64";
/// Keys before any `[section]` land here when parsing native INI.
inline constexpr const char* kIniDefaultSection = "__default__";

class IniParser : public Lexer {
public:
  explicit IniParser(const std::string& src) : Lexer(src) {}

  JsonElement parseDocument();
};

std::string formatIniFromJson(const JsonElement& root, std::size_t depth = 0,
                              const FormatEmitOptions& emitOpts = FormatEmitOptions{});
