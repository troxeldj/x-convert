#include "cli.hpp"

#include <exception>
#include <iostream>

int main(int argc, char* argv[]) {
  try {
    CLI cli(argc, argv);
    return cli.run();
  } catch (const std::exception& e) {
    std::cerr << e.what() << std::endl;
    return 1;
  }
}
