#pragma once

#include <cstddef>
#include <string>
#include <vector>
#include <unordered_map>

enum ArgumentType {
  ARGUMENT_TYPE_FLAG,
  ARGUMENT_TYPE_VALUE,
  ARGUMENT_TYPE_POSITIONAL
};

class Argument {
private:
  std::string name;
  ArgumentType type;
  std::string description;
  bool required;

public:
  Argument(const std::string& name, ArgumentType type, const std::string& description, bool required);
  Argument(const Argument& other);
  Argument& operator=(const Argument& other);

  bool isRequired() const;
  std::string getName() const;
  ArgumentType getType() const;
  std::string getDescription() const;
};

class ArgumentParser {
private:
  std::string programName;
  std::string description;
  std::vector<Argument> arguments;
  std::unordered_map<std::string, std::string> parsedValues;
  std::vector<std::string> positionalValues;

  const Argument* findArgumentDefinition(const std::string& name) const;
  const Argument* findNextPositionalDefinition(std::size_t index) const;
  static bool isArgumentToken(const std::string& token);

public:
  ArgumentParser(const std::string& programName, const std::string& description);
  void addArgument(const std::string& name, ArgumentType type, const std::string& description, bool required);
  void parse(int argc, char* argv[]);
  void printHelp() const;
  std::vector<Argument> getArguments() const;
  bool hasValue(const std::string& name) const;
  std::string getValue(const std::string& name) const;
  std::vector<std::string> getPositionalValues() const;
};
