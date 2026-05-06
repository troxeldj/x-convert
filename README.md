# x-convert

A small C++17 project that parses several structured text formats and converts between them. All interchange goes through a single **canonical** representation: `JsonElement` (defined in [`json_parser.hpp`](src/json_parser/json_parser.hpp); [`document.hpp`](src/document.hpp) typedefs it as `CanonicalDocument`).

Supported syntaxes today: **json**, **yaml** (flow JSON-like syntax plus a **tier‑A block** subset), **toml**, **xml**, and **ini**.

## Build and test

Continuous integration runs `make verify` on push and pull requests ([`.github/workflows/ci.yml`](.github/workflows/ci.yml)): Ubuntu with GCC and Clang, and macOS with Clang.

From the repository root:

| Command | Purpose |
|--------|---------|
| `make` | Builds the CLI (`bin/x-convert`) only. |
| `make tests` / `make test` | Builds `bin/test` only. |
| `make release` | Clean build of `bin/x-convert` and `bin/test` with `-O2 -DNDEBUG` (optimize for redistribution). |
| `make run-tests` | Build (if needed) and run the test binary. |
| `make verify` / `make check` | Build `bin/x-convert` and both test binaries, run tests and ASan/UBSan, and smoke-check `x-convert --version`. |
| `make install` | Install `bin/x-convert` to `$(BINDIR)` (default: `PREFIX=/usr/local`). Set `DESTDIR` for staged installs. |

The default toolchain is `CXX=clang++` with `CXXFLAGS=-std=c++17 -Wall -Wextra -Wpedantic -g` (see [`Makefile`](Makefile)); override `CXX` or `CXXFLAGS` as needed. The semantic version baked into **`x-convert --version`** is read from the [`VERSION`](VERSION) file at compile time (`CPPFLAGS -DX_PARSER_VERSION`).

## Command-line interface

The entrypoint is [`src/cli.cpp`](src/cli.cpp) (wired from [`src/main_app.cpp`](src/main_app.cpp)). The built executable is `bin/x-convert` (see [`Makefile`](Makefile)); after `make` or `make x-convert`, use that path so you pick up newly registered formats. A **`x-convert` symlink** at the repository root points at `bin/x-convert` for shorter commands—replace any old standalone `x-convert` file from an earlier build so it does not shadow the updated binary.

Examples:

```text
bin/x-convert [-i format] [-if file|-] [-o format] [-of file|-]
bin/x-convert -idir ./in -od ./out -o yaml
```

- **`-i`** — Input format (optional). If omitted, the CLI infers from **`-if`**’s file extension (`.json`, `.yaml`/`.yml`, `.toml`, `.xml`, `.ini`, `.cfg`) or tries a **content sniff** (JSON → YAML → TOML → XML → INI until one parses). Explicit `-i` always wins.
- **`-if`** — Input path; use **`-`** or omit for **stdin**.
- **`-o`** — Output format (default: infer from known **`-of`** extension, else same as inferred/selected input format). With no **`-of`**, output goes to **stdout** (so `-i json -if a.json -o yaml` writes YAML to stdout).
- **`-of`** — Output path; use **`-`** for **stdout**. If **`-o`** is omitted and **`-of`** has a known extension (`.json`, `.yaml`/`.yml`, `.toml`, `.xml`, `.ini`, `.cfg`), output format is inferred from that extension. If both **`-o`** and a known **`-of`** extension are present, they must match.
- **`-idir` / `-od`** — **Batch mode**: convert each **regular file** in `-idir` and write `stem.<ext>` into `-od`. Requires **`-o`** (output format); optional **`-i`** forces the same input format for every file. Failures are printed to **stderr** and the process exits with status **1** if any file failed.
- **`--indent`** *N* — Spaces per indent level for pretty emission (0–64; default 2). Affects JSON/XML/YAML block output.
- **`--sort-keys`** — Emit object/mapping keys in sorted order (JSON, YAML block, TOML dotted tables, INI sections).
- **`--no-final-newline`** — Do not append a newline after the document (default is to append one).
- **`-h` / `--help`** — Help text (also lists all formats).
- **`-V` / `--version`** — Print the `x-convert` version string and exit (from [`VERSION`](VERSION) at build time).

Unless **`--no-final-newline`** is set, the program appends a single newline after each successful conversion.

Conversion follows the same path as [`convertFormats`](src/format_registry.hpp): parse input text to `CanonicalDocument`, then render with the output format handler.

## Architecture

### Lexer

[`Lexer`](src/lexer.hpp) holds the source string and a cursor (`index`). It provides helpers such as `peek`, `advance`, `skipWhitespace`, and literal matching. Each parser subclasses `Lexer` and walks the input character by character.

### Parsers and native ASTs

| Component | Header | Role |
|-----------|--------|------|
| JSON | [`json_parser.hpp`](src/json_parser/json_parser.hpp) | `JsonParser` → `JsonElement` trees (`JsonType`: null, boolean, number, string, array, object). |
| YAML | [`yaml_parser.hpp`](src/yaml_parser/yaml_parser.hpp) | `YamlParser` → `YamlElement` (`YamlType`: null, bool, int, float, string, sequence, mapping). Accepts **flow** YAML (`{...}` / `[...]` like JSON) and **tier‑A block** YAML: space indentation only (tabs rejected), `#` line/end-of-line comments (outside quotes), optional `---` markers, block mappings (`plainKey:` or `"quoted":`) and block sequences (`-`), nested structures, and JSON‑compatible scalars or quoted strings. Block scalars (`\|`, `>`), anchors/aliases, tags, and YAML 1.1 truthy strings are **not** implemented. Code is split for clarity: [`yaml_parser.cpp`](src/yaml_parser/yaml_parser.cpp) (flow parsing + `YamlElement` helpers), [`yaml_block.cpp`](src/yaml_parser/yaml_block.cpp) / [`yaml_block.hpp`](src/yaml_parser/yaml_block.hpp) (block parse), [`yaml_emit.cpp`](src/yaml_parser/yaml_emit.cpp) (formatting), [`yaml_detail.hpp`](src/yaml_parser/yaml_detail.hpp) (trim, comment stripping, plain-key rules). |
| TOML | [`toml_parser.hpp`](src/toml_parser/toml_parser.hpp) | `TomlParser` → `TomlElement` (`TomlType`: same categories as YAML—mapping models tables, sequence arrays). Tables use `[header]` / `[[array-of-tables]]`; root documents may be a single scalar/array (mirroring YAML root values). **`null`** is accepted as a non-standard keyword so JSON null round-trips. Text emission is implemented in [`toml_emit.cpp`](src/toml_parser/toml_emit.cpp); parsing lives in [`toml_parser.cpp`](src/toml_parser/toml_parser.cpp). |
| XML | [`xml_parser.hpp`](src/xml_parser/xml_parser.hpp) | `XMLParser` → `XMLElement` (open/close/self-closing tags and text nodes). |
| INI | [`ini_parser.hpp`](src/ini_parser/ini_parser.hpp) | `IniParser` → `JsonElement`: sections map to nested objects; keys before any `[section]` map under `__default__`. Arbitrary JSON uses a reserved `[__json__]` / `b64=` envelope (see [`ini_emit.cpp`](src/ini_parser/ini_emit.cpp)) so cross-format tests stay lossless. |

Formatting helpers (`formatJsonElement`, `formatYamlElement`, `formatTomlElement`, `formatXmlElement`, `formatIniFromJson`) turn values back into text.

### Canonical hub and bridges

- **Canonical document** — [`CanonicalDocument`](src/document.hpp) is typedef’d to [`JsonElement`](src/json_parser/json_parser.hpp). Cross-format conversion always passes through this type.
- **YAML / TOML mapping** — [`flow_json_bridge.hpp`](src/detail/flow_json_bridge.hpp) holds the shared JSON↔`YamlElement` / `TomlElement` conversion logic; [`yaml_json_bridge.hpp`](src/yaml_parser/yaml_json_bridge.hpp) and [`toml_json_bridge.hpp`](src/toml_parser/toml_json_bridge.hpp) wrap it with format-specific trait structs.
- **YAML** — [`yaml_json_bridge.hpp`](src/yaml_parser/yaml_json_bridge.hpp) exposes `yamlToJson` and `jsonToYaml`.
- **TOML** — [`toml_json_bridge.hpp`](src/toml_parser/toml_json_bridge.hpp) exposes `tomlToJson` and `jsonToToml`.
- **XML** — [`xml_json_bridge.hpp`](src/xml_parser/xml_json_bridge.hpp) defines `xmlToJson` and `jsonToXml`. Generic XML maps to a structured JSON encoding (elements with `type`, `name`, `attributes`, `children`, etc.); JSON scalars and arrays/objects also map to a predictable XML shape when rendering from canonical JSON.

YAML **`pretty` output** uses **block style** for non-empty mappings and sequences (and `{}` / `[]` for empty composites); scalars stay compact. Flow-style documents still parse first when they consume the whole input.

### Format registry

[`FormatRegistry`](src/format_registry.hpp) stores `FormatHandler` entries:

- **`parseToJson`** — `std::string` → `CanonicalDocument`.
- **`renderFromJson`** — `CanonicalDocument` → `std::string`, given [`FormatEmitOptions`](src/format_emit_options.hpp) (`indentStep`, `sortObjectKeys`).
- **`pretty`** — Parse then pretty-print in the same format (identity path in [`convertFormats`](src/format_registry.hpp)); receives the same emit options.

[`defaultRegistry()`](src/format_registry.cpp) registers handlers built in [`json_format.hpp`](src/json_parser/json_format.hpp), [`yaml_format.hpp`](src/yaml_parser/yaml_format.hpp), [`toml_format.hpp`](src/toml_parser/toml_format.hpp), [`xml_format.hpp`](src/xml_parser/xml_format.hpp), and [`ini_format.hpp`](src/ini_parser/ini_format.hpp).

### Tests

The test harness lives under [`tests/`](tests/). Shared helpers such as [`loadTextFixture`](tests/tests.hpp), [`jsonDeepEqual`](tests/tests.hpp), and [`jsonNearlyEqual`](tests/tests.hpp) support parser and conversion suites. [`conversion_tests.cpp`](tests/conversion_tests.cpp) runs a **cross-format matrix** over JSON fixtures in [`tests/test_data/json/`](tests/test_data/json/) (every registered format as source and destination), plus **YAML / TOML / INI / XML** round-trips through the canonical JSON hub using files under [`tests/test_data/yaml/`](tests/test_data/yaml/), [`tests/test_data/toml/`](tests/test_data/toml/), [`tests/test_data/ini/`](tests/test_data/ini/), and [`tests/test_data/xml/`](tests/test_data/xml/) (XML also keeps small inline document checks).

**Load / smoke tests** in [`tests/load_tests.cpp`](tests/load_tests.cpp) build large documents in memory (repeat count `kLargeRepeat` in that file, default 5000) and parse them with each native parser, checking structure and printing parse time to stdout. Increase or decrease `kLargeRepeat` if your machine or CI is slower or faster. **Adding a new format does not extend load tests automatically** — opt in by adding a parser/build case in [`load_tests.cpp`](tests/load_tests.cpp) when the format supports a cheap linear stress document.

Shared test helpers include [`fixtureRelPath`](tests/tests.hpp) and [`TEST_ASSERT`](tests/tests.hpp) for shorter fixture paths and assertions. JSON matrix paths are centralized in [`tests/json_matrix_fixtures.hpp`](tests/json_matrix_fixtures.hpp). Conversion tests also run **`ConversionPrettySmokePerFormat`** ([`conversion_tests.cpp`](tests/conversion_tests.cpp)): same format in/out exercises each handler’s `pretty` path via [`convertFormats`](src/format_registry.hpp).

## Adding a new format

End-to-end steps (parser layout, `FormatHandler` fields, registry, Makefile, tests, pitfalls) live in **[`docs/ADDING_A_FORMAT.md`](docs/ADDING_A_FORMAT.md)**.

At a glance:

1. Reach **`JsonElement`** — Parse directly, or parse to a native AST and bridge (like YAML/TOML/XML).
2. Add **`makeFooFormatHandler()`** in `src/<name>_parser/<name>_format.hpp` with `parseToJson`, `renderFromJson`, and `pretty`, mirroring existing [`*_format.hpp`](src/json_parser/json_format.hpp) bundles.
3. **Register** in [`defaultRegistry()`](src/format_registry.cpp); extend [`Makefile`](Makefile) `APP_SRCS` / `TEST_SRCS`.
4. **Test** — Parser suite under `tests/<name>_parser/`, JSON matrix entries in [`tests/json_matrix_fixtures.hpp`](tests/json_matrix_fixtures.hpp), optional native fixtures and [`tests/load_tests.cpp`](tests/load_tests.cpp).

Then run `make verify`.
