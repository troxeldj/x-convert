#include "argument_parser.hpp"

#include <iostream>
#include <stdexcept>

namespace {
bool isKnownArgumentToken(const std::vector<Argument>& arguments, const std::string& token) {
  for (const Argument& argument : arguments) {
    if (argument.getName() == token) return true;
  }
  return false;
}
}

Argument::Argument(const std::string& name, ArgumentType type, const std::string& description, bool required)
    : name(name), type(type), description(description), required(required) {
  if (name.empty()) throw std::invalid_argument("Argument name cannot be empty");
}

Argument::Argument(const Argument& other) = default;
Argument& Argument::operator=(const Argument& other) = default;

bool Argument::isRequired() const { return required; }
std::string Argument::getName() const { return name; }
ArgumentType Argument::getType() const { return type; }
std::string Argument::getDescription() const { return description; }

ArgumentParser::ArgumentParser(const std::string& programName, const std::string& description)
    : programName(programName), description(description) {}

bool ArgumentParser::isArgumentToken(const std::string& token) {
  return !token.empty() && token.front() == '-';
}

const Argument* ArgumentParser::findArgumentDefinition(const std::string& name) const {
  for (const Argument& argument : arguments) {
    if (argument.getName() == name) return &argument;
  }
  return nullptr;
}

const Argument* ArgumentParser::findNextPositionalDefinition(std::size_t index) const {
  std::size_t positionalIndex = 0;
  for (const Argument& argument : arguments) {
    if (argument.getType() != ARGUMENT_TYPE_POSITIONAL) continue;
    if (positionalIndex == index) return &argument;
    ++positionalIndex;
  }
  return nullptr;
}

void ArgumentParser::addArgument(const std::string& name, ArgumentType type, const std::string& description, bool required) {
  if (findArgumentDefinition(name) != nullptr) throw std::invalid_argument("Duplicate argument: " + name);
  arguments.emplace_back(name, type, description, required);
}

void ArgumentParser::parse(int argc, char* argv[]) {
  if (argv == nullptr || argc <= 0) throw std::invalid_argument("Invalid command line arguments");

  parsedValues.clear();
  positionalValues.clear();

  for (int i = 1; i < argc; ++i) {
    std::string token = argv[i];

    if (isArgumentToken(token)) {
      const Argument* argument = findArgumentDefinition(token);
      if (argument == nullptr) throw std::runtime_error("Unknown argument: " + token);
      if (parsedValues.find(token) != parsedValues.end()) throw std::runtime_error("Duplicate argument: " + token);

      if (argument->getType() == ARGUMENT_TYPE_FLAG) {
        parsedValues[token] = "true";
        continue;
      }

      if (i + 1 >= argc) throw std::runtime_error("Missing value for argument: " + token);
      std::string value = argv[++i];
      if (isArgumentToken(value) && isKnownArgumentToken(arguments, value)) {
        throw std::runtime_error("Missing value for argument: " + token);
      }
      parsedValues[token] = value;
      continue;
    }

    const Argument* positional = findNextPositionalDefinition(positionalValues.size());
    if (positional == nullptr) throw std::runtime_error("Unexpected positional argument: " + token);
    positionalValues.push_back(token);
    parsedValues[positional->getName()] = token;
  }

  for (const Argument& argument : arguments) {
    if (argument.isRequired() && parsedValues.find(argument.getName()) == parsedValues.end()) {
      throw std::runtime_error("Missing required argument: " + argument.getName());
    }
  }

}

void ArgumentParser::printHelp() const {
  std::cout << "Usage: " << programName << '\n';
  if (!description.empty()) std::cout << '\n' << description << '\n';

  std::cout << '\n' << "Arguments:" << '\n';
  for (const Argument& argument : arguments) {
    std::cout << "  " << argument.getName()
              << (argument.getType() == ARGUMENT_TYPE_FLAG ? " [flag]" : "")
              << (argument.isRequired() ? " (required)" : " (optional)")
              << " - " << argument.getDescription() << '\n';
  }
}

std::vector<Argument> ArgumentParser::getArguments() const { return arguments; }

bool ArgumentParser::hasValue(const std::string& name) const {
  return parsedValues.find(name) != parsedValues.end();
}

std::string ArgumentParser::getValue(const std::string& name) const {
  const auto it = parsedValues.find(name);
  if (it == parsedValues.end()) throw std::out_of_range("Missing parsed value: " + name);
  return it->second;
}

std::vector<std::string> ArgumentParser::getPositionalValues() const { return positionalValues; }
