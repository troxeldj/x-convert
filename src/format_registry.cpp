#include "format_registry.hpp"

#include "ini_parser/ini_format.hpp"
#include "json_parser/json_format.hpp"
#include "toml_parser/toml_format.hpp"
#include "xml_parser/xml_format.hpp"
#include "yaml_parser/yaml_format.hpp"

void FormatRegistry::registerFormat(FormatHandler handler) {
  handlers.push_back(std::move(handler));
}

const FormatHandler* FormatRegistry::find(const std::string& name) const {
  for (const FormatHandler& handler : handlers) {
    if (handler.name == name) return &handler;
  }
  return nullptr;
}

bool FormatRegistry::contains(const std::string& name) const {
  return find(name) != nullptr;
}

std::vector<std::string> FormatRegistry::names() const {
  std::vector<std::string> out;
  out.reserve(handlers.size());
  for (const FormatHandler& handler : handlers) out.push_back(handler.name);
  return out;
}

FormatRegistry defaultRegistry() {
  FormatRegistry registry;
  registry.registerFormat(makeJsonFormatHandler());
  registry.registerFormat(makeYamlFormatHandler());
  registry.registerFormat(makeTomlFormatHandler());
  registry.registerFormat(makeXmlFormatHandler());
  registry.registerFormat(makeIniFormatHandler());
  return registry;
}
