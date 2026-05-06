#include "cli_tests.hpp"

#include "tests.hpp"
#include "../src/cli.hpp"
#include "../src/format_registry.hpp"

#include <filesystem>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {
class TempDirGuard {
public:
  TempDirGuard() {
    dir_ = fs::temp_directory_path() / fs::path("x_convert_cli_tests_" + std::to_string(std::rand()));
    fs::create_directories(dir_);
  }

  ~TempDirGuard() { fs::remove_all(dir_); }

  const fs::path& path() const { return dir_; }

private:
  fs::path dir_;
};

int runCli(const std::vector<std::string>& args) {
  std::vector<std::string> storage = args;
  std::vector<char*> argv;
  argv.reserve(storage.size());
  for (std::string& item : storage) argv.push_back(item.data());
  CLI cli(static_cast<int>(argv.size()), argv.data());
  return cli.run();
}

void assertCanonicalMatchesIniInput(const std::string& iniInput, const std::string& outputText,
                                    const std::string& outputFormat) {
  const FormatRegistry registry = defaultRegistry();
  const FormatHandler* iniHandler = registry.find("ini");
  const FormatHandler* outHandler = registry.find(outputFormat);
  TEST_ASSERT(iniHandler != nullptr && outHandler != nullptr, "Expected format handlers");
  const CanonicalDocument expected = iniHandler->parseToJson(iniInput);
  const CanonicalDocument got = outHandler->parseToJson(outputText);
  TEST_ASSERT_JSON_EQ(expected, got, "Canonical content mismatch");
}

void testCliInfersOutputFormatFromOutputExtension() {
  TempDirGuard tmp;
  const std::string iniPath = fixtureRelPath("ini/quoted.ini");
  const fs::path outPath = tmp.path() / "out.json";
  const std::string iniInput = loadTextFixture(iniPath);

  const int rc = runCli({"x-convert", "-if", iniPath, "-of", outPath.string()});
  TEST_ASSERT(rc == 0, "Expected CLI success");

  const std::string outText = loadTextFixture(outPath.string());
  assertCanonicalMatchesIniInput(iniInput, outText, "json");
}

void testCliFallsBackToInputFormatForUnknownOutputExtension() {
  TempDirGuard tmp;
  const std::string iniPath = fixtureRelPath("ini/quoted.ini");
  const fs::path outPath = tmp.path() / "out.customext";
  const std::string iniInput = loadTextFixture(iniPath);

  const int rc = runCli({"x-convert", "-if", iniPath, "-of", outPath.string()});
  TEST_ASSERT(rc == 0, "Expected CLI success");

  const std::string outText = loadTextFixture(outPath.string());
  assertCanonicalMatchesIniInput(iniInput, outText, "ini");
}

void testCliAllowsExplicitMatchingOutputFormatAndExtension() {
  TempDirGuard tmp;
  const std::string iniPath = fixtureRelPath("ini/quoted.ini");
  const fs::path outPath = tmp.path() / "out.json";
  const std::string iniInput = loadTextFixture(iniPath);

  const int rc = runCli({"x-convert", "-if", iniPath, "-o", "json", "-of", outPath.string()});
  TEST_ASSERT(rc == 0, "Expected CLI success");

  const std::string outText = loadTextFixture(outPath.string());
  assertCanonicalMatchesIniInput(iniInput, outText, "json");
}

void testCliRejectsExplicitMismatchedOutputFormatAndExtension() {
  TempDirGuard tmp;
  const std::string iniPath = fixtureRelPath("ini/quoted.ini");
  const fs::path outPath = tmp.path() / "out.json";
  bool threwMismatch = false;

  try {
    (void)runCli({"x-convert", "-if", iniPath, "-o", "yaml", "-of", outPath.string()});
  } catch (const std::exception& ex) {
    const std::string msg = ex.what();
    threwMismatch = msg.find("Output format mismatch") != std::string::npos;
  }

  TEST_ASSERT(threwMismatch, "Expected mismatch error for -o and -of extension conflict");
}
}  // namespace

int runCliTests() {
  return runSuite({
      {"CliInfersOutputFormatFromOutputExtension", testCliInfersOutputFormatFromOutputExtension},
      {"CliFallsBackToInputFormatForUnknownOutputExtension", testCliFallsBackToInputFormatForUnknownOutputExtension},
      {"CliAllowsExplicitMatchingOutputFormatAndExtension", testCliAllowsExplicitMatchingOutputFormatAndExtension},
      {"CliRejectsExplicitMismatchedOutputFormatAndExtension", testCliRejectsExplicitMismatchedOutputFormatAndExtension},
  });
}
