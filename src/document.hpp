#pragma once

#include "json_parser/json_parser.hpp"

/// Canonical interchange representation for cross-format conversion.
/// Every supported format implements parse → CanonicalDocument and CanonicalDocument → text.
using CanonicalDocument = JsonElement;
