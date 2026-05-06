#pragma once

#include "yaml_parser.hpp"

#include <string>

namespace yaml_block {

YamlElement parseDocument(const std::string& src);

/// True when flow parsing failed but the source looks like tier-A block YAML (so we retry as block).
bool shouldRetryAsBlock(const std::string& src);

}  // namespace yaml_block
