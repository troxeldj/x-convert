#pragma once

#include "argument_parser/argument_parser.hpp"
#include "format_registry.hpp"

class CLI {
private:
  int argc;
  char** argv;
  ArgumentParser parser;
  FormatRegistry registry;

public:
  CLI(int argc, char* argv[]);
  void printHelp() const;
  int run();
};
