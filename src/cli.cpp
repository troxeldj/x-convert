#include "cli.hpp"

#include "format_emit_options.hpp"
#include "format_registry.hpp"

#ifndef X_PARSER_VERSION
#define X_PARSER_VERSION "dev"
#endif

#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

namespace fs = std::filesystem;

namespace {

std::string joinNames(const std::vector<std::string>& names, const std::string& sep) {
  std::string out;
  for (std::size_t i = 0; i < names.size(); ++i) {
    if (i > 0) out += sep;
    out += names[i];
  }
  return out;
}

std::string normalizeDashIn(const std::string& pathOrDash) { return pathOrDash == "-" ? std::string{} : pathOrDash; }

std::string normalizeDashOut(const std::string& pathOrDash) {
  if (pathOrDash == "-") return {};
  return pathOrDash;
}

std::string loadInputFile(const std::string& path) {
  std::ifstream input(path);
  if (!input) throw std::runtime_error("Failed to open input file: " + path);
  std::ostringstream buffer;
  buffer << input.rdbuf();
  return buffer.str();
}

std::string loadStdin() {
  std::ostringstream buffer;
  buffer << std::cin.rdbuf();
  return buffer.str();
}

std::string loadInput(const std::string& path) {
  if (path.empty()) return loadStdin();
  return loadInputFile(path);
}

void writeOutput(const std::string& path, const std::string& contents) {
  if (path.empty()) {
    std::cout << contents;
    return;
  }
  std::ofstream output(path);
  if (!output) throw std::runtime_error("Failed to open output file: " + path);
  output << contents;
  if (!output) throw std::runtime_error("Failed to write output file: " + path);
}

bool isHelpRequested(int argc, char* argv[]) {
  for (int i = 1; i < argc; ++i) {
    std::string token = argv[i];
    if (token == "-h" || token == "--help") return true;
  }
  return false;
}

bool isVersionRequested(int argc, char* argv[]) {
  for (int i = 1; i < argc; ++i) {
    const std::string token = argv[i];
    if (token == "-V" || token == "--version") return true;
  }
  return false;
}

void printVersionLine() {
  std::cout << "x-convert " << X_PARSER_VERSION << '\n';
}

std::string toLower(std::string s) {
  for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return s;
}

const std::unordered_map<std::string, std::string> kExtToFormat{
    {"json", "json"}, {"yaml", "yaml"}, {"yml", "yaml"}, {"toml", "toml"},
    {"xml", "xml"},   {"ini", "ini"},   {"cfg", "ini"},
};

std::optional<std::string> formatFromFilename(const std::string& path) {
  if (path.empty() || path == "-") return std::nullopt;
  const std::size_t slash = path.find_last_of("/\\");
  std::string base = slash == std::string::npos ? path : path.substr(slash + 1);
  const std::size_t dot = base.rfind('.');
  if (dot == std::string::npos || dot + 1 >= base.size()) return std::nullopt;
  const std::string ext = toLower(base.substr(dot + 1));
  const auto it = kExtToFormat.find(ext);
  if (it == kExtToFormat.end()) return std::nullopt;
  return it->second;
}

std::string extensionForFormat(const std::string& fmt) {
  if (fmt == "yaml") return "yaml";
  return fmt;
}

constexpr const char* kSniffOrder[] = {"json", "yaml", "toml", "xml", "ini"};

std::optional<std::string> sniffFormatContent(const std::string& text, const FormatRegistry& registry) {
  for (const char* name : kSniffOrder) {
    const FormatHandler* h = registry.find(name);
    if (!h) continue;
    try {
      (void)h->parseToJson(text);
      return std::string(name);
    } catch (const std::exception&) {
      continue;
    }
  }
  return std::nullopt;
}

std::string resolveInputFormat(const std::string& explicitFmt, const std::string& inputPath,
                               const std::string& loadedText, const FormatRegistry& registry) {
  if (!explicitFmt.empty()) {
    if (!registry.contains(explicitFmt)) throw std::runtime_error("Unsupported input format: " + explicitFmt);
    return explicitFmt;
  }
  if (auto guess = formatFromFilename(inputPath)) {
    if (!registry.contains(*guess)) throw std::runtime_error("Unsupported inferred format: " + *guess);
    return *guess;
  }
  if (auto sniffed = sniffFormatContent(loadedText, registry)) {
    if (!registry.contains(*sniffed)) throw std::runtime_error("Unsupported inferred format: " + *sniffed);
    return *sniffed;
  }
  throw std::runtime_error(
      "Could not infer input format (unknown extension or ambiguous content); specify -i with one of: " +
      joinNames(registry.names(), ", "));
}

std::string resolveOutputFormat(const std::string& explicitFmt, const std::string& inputFormat,
                                const FormatRegistry& registry) {
  const std::string use = explicitFmt.empty() ? inputFormat : explicitFmt;
  if (!registry.contains(use)) throw std::runtime_error("Unsupported output format: " + use);
  return use;
}

std::string resolveOutputFormatWithOutputPath(const std::string& explicitFmt, const std::string& inputFormat,
                                              const std::string& outputPath, const FormatRegistry& registry) {
  const std::optional<std::string> outputPathFmt = formatFromFilename(outputPath);
  if (!explicitFmt.empty()) {
    const std::string resolved = resolveOutputFormat(explicitFmt, inputFormat, registry);
    if (outputPathFmt && *outputPathFmt != resolved) {
      throw std::runtime_error("Output format mismatch: -o " + resolved + " conflicts with -of extension (" +
                               *outputPathFmt + ")");
    }
    return resolved;
  }
  if (outputPathFmt) return resolveOutputFormat(*outputPathFmt, inputFormat, registry);
  return resolveOutputFormat("", inputFormat, registry);
}

FormatEmitOptions emitOptionsFromParser(const ArgumentParser& parser) {
  FormatEmitOptions o;
  if (parser.hasValue("--indent")) {
    try {
      const unsigned long n = std::stoul(parser.getValue("--indent"));
      if (n > 64) throw std::runtime_error("--indent too large (max 64)");
      o.indentStep = static_cast<std::size_t>(n);
    } catch (const std::exception&) {
      throw std::runtime_error("--indent expects a non-negative integer (0–64)");
    }
  }
  if (parser.hasValue("--sort-keys")) o.sortObjectKeys = true;
  return o;
}

}  // namespace

CLI::CLI(int argc, char* argv[])
    : argc(argc), argv(argv),
      parser("x-convert", "Convert between supported document formats"),
      registry(defaultRegistry()) {
  parser.addArgument("-i", ARGUMENT_TYPE_VALUE, "Input format (optional if extension or content infers)", false);
  parser.addArgument("-if", ARGUMENT_TYPE_VALUE, "Input file (- or omit for stdin)", false);
  parser.addArgument("-idir", ARGUMENT_TYPE_VALUE, "Input directory (batch mode; pairs with -od)", false);
  parser.addArgument("-od", ARGUMENT_TYPE_VALUE, "Output directory for batch mode", false);
  parser.addArgument("-o", ARGUMENT_TYPE_VALUE, "Output format (omit with -of .ext → infer from extension; alone → stdout)",
                     false);
  parser.addArgument("-of", ARGUMENT_TYPE_VALUE, "Output file (- for stdout)", false);
  parser.addArgument("--indent", ARGUMENT_TYPE_VALUE, "Spaces per indent level (default 2)", false);
  parser.addArgument("--sort-keys", ARGUMENT_TYPE_FLAG, "Sort object keys in emitted JSON/YAML/TOML/INI", false);
  parser.addArgument("--no-final-newline", ARGUMENT_TYPE_FLAG, "Do not append newline after output", false);
  parser.addArgument("-h", ARGUMENT_TYPE_FLAG, "Show help", false);
}

void CLI::printHelp() const {
  const std::string formats = joinNames(registry.names(), "|");
  std::cout << "Usage:\n"
            << "  x-convert [-i " << formats << "] [-if file|-] [-o " << formats << "] [-of file|-]\n"
            << "  x-convert -idir <dir> -od <dir> -o " << formats << " [-i " << formats << "]\n"
            << "\n"
            << "Single-file / stdin:\n"
            << "  -i    Input format (optional: infer from -if extension, else from content)\n"
            << "  -if   Input path; use - or omit for stdin\n"
            << "  -o    Output format (default: infer from -of extension, else same as input). With no -of, write to stdout\n"
            << "  -of   Output path; use - for stdout. If -o is also set, its format must match known -of extensions\n"
            << "  -V, --version          Print version and exit\n"
            << "  --indent N            Indentation width (default 2)\n"
            << "  --sort-keys           Lexicographic key order when emitting\n"
            << "  --no-final-newline    Omit trailing newline after document\n"
            << "\n"
            << "Batch (one output file per input file in -od):\n"
            << "  -idir <dir>  -od <dir>  -o <format>  [-i <format>]\n"
            << "  Per file: -i overrides; else extension, else content sniff. Errors list all failures.\n"
            << "\n"
            << "Formats: " << joinNames(registry.names(), ", ") << "\n";
}

int CLI::run() {
  if (isHelpRequested(argc, argv)) {
    printHelp();
    return 0;
  }
  if (isVersionRequested(argc, argv)) {
    printVersionLine();
    return 0;
  }

  parser.parse(argc, argv);

  const bool batch = parser.hasValue("-idir");
  if (batch) {
    if (!parser.hasValue("-od")) throw std::runtime_error("Batch mode requires -od output directory");
    if (!parser.hasValue("-o")) throw std::runtime_error("Batch mode requires -o output format");
    if (parser.hasValue("-if") || parser.hasValue("-of"))
      throw std::runtime_error("Batch mode does not use -if/-of (use -idir/-od)");
  }

  const FormatEmitOptions emitOpts = emitOptionsFromParser(parser);
  const bool finalNewline = !parser.hasValue("--no-final-newline");

  if (batch) {
    const fs::path inDir(parser.getValue("-idir"));
    const fs::path outDir(parser.getValue("-od"));
    if (!fs::is_directory(inDir)) throw std::runtime_error("Not a directory: " + inDir.string());
    fs::create_directories(outDir);

    const std::string explicitIn = parser.hasValue("-i") ? parser.getValue("-i") : "";
    const std::string outFmt = parser.getValue("-o");
    if (!registry.contains(outFmt)) throw std::runtime_error("Unsupported output format: " + outFmt);

    std::vector<std::string> errors;
    for (const fs::directory_entry& ent : fs::directory_iterator(inDir)) {
      if (!ent.is_regular_file()) continue;
      const fs::path inPath = ent.path();
      try {
        const std::string text = loadInputFile(inPath.string());
        const std::string inFmt = resolveInputFormat(explicitIn, inPath.string(), text, registry);
        const std::string converted =
            convertFormats(registry, inFmt, outFmt, text, emitOpts) + (finalNewline ? "\n" : "");
        const fs::path dest = outDir / (inPath.stem().string() + "." + extensionForFormat(outFmt));
        writeOutput(dest.string(), converted);
      } catch (const std::exception& ex) {
        errors.push_back(inPath.filename().string() + ": " + ex.what());
      }
    }
    for (const std::string& line : errors) std::cerr << line << '\n';
    if (!errors.empty()) {
      std::cerr << "batch: " << errors.size() << " file(s) failed\n";
      return 1;
    }
    return 0;
  }

  const std::string inputPath = normalizeDashIn(parser.hasValue("-if") ? parser.getValue("-if") : "");
  const std::string loaded = loadInput(inputPath);

  const std::string inputFormat =
      resolveInputFormat(parser.hasValue("-i") ? parser.getValue("-i") : "", inputPath, loaded, registry);

  const std::string outputPath =
      normalizeDashOut(parser.hasValue("-of") ? parser.getValue("-of") : "");

  const std::string outputFormat = resolveOutputFormatWithOutputPath(
      parser.hasValue("-o") ? parser.getValue("-o") : "", inputFormat, outputPath, registry);

  std::string out = convertFormats(registry, inputFormat, outputFormat, loaded, emitOpts);
  if (finalNewline) out += '\n';
  writeOutput(outputPath, out);
  return 0;
}
