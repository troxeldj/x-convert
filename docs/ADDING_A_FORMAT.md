# Adding a new format (parser + registry integration)

This guide walks through wiring a **new syntax** into the project so it participates in the CLI, [`convertFormats`](../src/format_registry.hpp), and the test suites. It assumes you are comfortable with C++17 and have skimmed [`README.md`](../README.md).

## Mental model

Every supported syntax ultimately speaks **one interchange type**: [`JsonElement`](../src/json_parser/json_parser.hpp), typedef’d as [`CanonicalDocument`](../src/document.hpp) in [`document.hpp`](../src/document.hpp).

```text
Input text  --parse-->  (native AST or JsonElement)  --bridge if needed-->  JsonElement
                                                                              |
Output text <--emit---  native AST or formatter     <--bridge if needed-----+
```

Cross-format conversion never shortcuts around `JsonElement`: source format parses to canonical JSON, destination format renders from canonical JSON ([`convertFormats`](../src/format_registry.hpp)).

When input and output format names are **equal**, [`convertFormats`](../src/format_registry.hpp) uses the handler’s **`pretty`** function (parse → pretty-print in place). That path must round-trip for lossless formats if you want CLI identity conversion and handler tests to succeed.

## Choose an integration strategy

### A. Parse directly into `JsonElement`

Use when your grammar maps cleanly onto JSON’s model (null, booleans, numbers, strings, arrays, objects). **JSON** does this in [`json_parser.hpp`](../src/json_parser/json_parser.hpp).

You still implement **`renderFromJson`** (pretty-print canonical JSON as your syntax) and **`pretty`** (parse text, then format the resulting tree).

### B. Native AST plus a bridge

Use when a dedicated tree type fits parsing or emission better than building `JsonElement` during the parse.

- **YAML / TOML** — Tree shapes mirror JSON closely; shared conversion lives in [`flow_json_bridge.hpp`](../src/detail/flow_json_bridge.hpp), with thin traits in [`yaml_json_bridge.hpp`](../src/yaml_parser/yaml_json_bridge.hpp) and [`toml_json_bridge.hpp`](../src/toml_parser/toml_json_bridge.hpp).
- **XML** — Encoding is bespoke; bridges live in [`xml_json_bridge.hpp`](../src/xml_parser/xml_json_bridge.hpp).
- **INI** — Parsed directly into [`JsonElement`](../src/json_parser/json_parser.hpp) (see [`ini_parser.cpp`](../src/ini_parser/ini_parser.cpp)). Because classic INI only maps a subset of JSON (nested objects whose leaves are scalars), [`formatIniFromJson`](../src/ini_parser/ini_emit.cpp) falls back to a reserved `[__json__]` section with base64-wrapped [`formatJsonCompact`](../src/json_parser/json_parser.hpp) for full hub round-trip—same idea as documenting any “narrow” syntax.

If you add another “JSON-like” scalar/collection AST, follow the YAML/TOML pattern: implement [`Element`](../src/element.hpp)-style nodes if helpful, then either reuse the flow-bridge traits pattern or write explicit `fooToJson` / `jsonToFoo` functions and keep them boringly explicit—avoid extra abstraction layers beyond what those files already show.

## Concrete checklist (files and wiring)

Replace `foo` with your format short name (lowercase, matches CLI `-i` value).

1. **Parser**
   - Typical layout: `src/foo_parser/foo_parser.hpp`, `src/foo_parser/foo_parser.cpp` (mirror [`yaml_parser`](../src/yaml_parser/) or [`toml_parser`](../src/toml_parser/)).
   - Subclass [`Lexer`](../src/lexer.hpp) like the existing parsers unless you have a strong reason not to.

2. **Emitter / formatter**
   - Implement `formatFooElement` (or equivalent) that turns your AST or `JsonElement` back into text. Split `.cpp` if the emitter is large (see TOML’s [`toml_emit.cpp`](../src/toml_parser/toml_emit.cpp)).

3. **Bridge (if needed)**
   - `src/foo_parser/foo_json_bridge.hpp`: `fooToJson`, `jsonToFoo`, using whatever mapping you document (see [`yaml_json_bridge.hpp`](../src/yaml_parser/yaml_json_bridge.hpp)).

4. **Format bundle**
   - Add `src/foo_parser/foo_format.hpp` defining `makeFooFormatHandler()` which returns a [`FormatHandler`](../src/format_registry.hpp):

     | Field | Role |
     |--------|------|
     | `parseToJson` | `std::string` document → `CanonicalDocument` |
     | `renderFromJson` | `CanonicalDocument` + [`FormatEmitOptions`](../src/format_emit_options.hpp) → text (use `indentStep`; optional `sortObjectKeys` where it applies) |
     | `pretty` | Parse then format with the same [`FormatEmitOptions`](../src/format_emit_options.hpp) |

   Copy the shape of [`json_format.hpp`](../src/json_parser/json_format.hpp), [`yaml_format.hpp`](../src/yaml_parser/yaml_format.hpp), etc.: four-line initializer, lambdas kept readable—do not introduce macros or generator templates unless you have an unusual need.

5. **Registry**
   - `#include` your `foo_format.hpp` from [`format_registry.cpp`](../src/format_registry.cpp).
   - Inside `defaultRegistry()` in that file, call `registry.registerFormat(makeFooFormatHandler());`.
   - The string returned as `FormatHandler::name` is what users pass to `-i` / `-o`.

6. **Build**
   - Add every new `.cpp` to **`APP_SRCS`** and **`TEST_SRCS`** in the [`Makefile`](../Makefile). (YAML already pulls in [`yaml_parser.cpp`](../src/yaml_parser/yaml_parser.cpp), [`yaml_block.cpp`](../src/yaml_parser/yaml_block.cpp), and [`yaml_emit.cpp`](../src/yaml_parser/yaml_emit.cpp)—mirror that pattern if you split other parsers.)

7. **CLI**
   - Handlers register only via the registry; [`CLI`](../src/cli.hpp) lists `registry.names()` in help.
   - If a new format should be **auto-detected**, extend extension mapping / sniff order in [`cli.cpp`](../src/cli.cpp) (`kExtToFormat`, `kSniffOrder`).

## Testing pyramid

Work top-down so failures are easy to localize.

### 1. Parser unit tests

- Add `tests/foo_parser/foo_parser_tests.hpp`, `tests/foo_parser/foo_parser_tests.cpp`.
- Register the suite from [`tests/tests.cpp`](../tests/tests.cpp) (same pattern as [`yaml_parser_tests`](../tests/yaml_parser/yaml_parser_tests.cpp)).
- Use [`loadTextFixture`](../tests/tests.hpp) and [`fixtureRelPath`](../tests/tests.hpp) for files under `tests/test_data/foo/`.

### 2. Cross-format matrix (JSON golden files)

Any JSON file listed in [`jsonMatrixFixturePaths()`](../tests/json_matrix_fixtures.hpp) is converted **from every format to every other format** via [`conversion_tests.cpp`](../tests/conversion_tests.cpp). Adding a format automatically grows the matrix.

- Add or reuse JSON fixtures under [`tests/test_data/json/`](../tests/test_data/json/).
- List each path in [`tests/json_matrix_fixtures.hpp`](../tests/json_matrix_fixtures.hpp); see [`tests/test_data/json/README.md`](../tests/test_data/json/README.md).

### 3. Handler / bridge confidence

- **YAML/TOML-style** handlers: [`assertHandlerPrettyRoundTripJson`](../tests/conversion_tests.cpp) (same file) compares `parseToJson(text)` with `parseToJson(pretty(text))` for native fixtures—add a similar loop for `foo` if lossless.
- **XML-style** canonical encoding: [`assertXmlCanonicalRoundTrip`](../tests/conversion_tests.cpp) shows the pattern for bridge round-trips.

### 4. Load / stress (optional)

[`load_tests.cpp`](../tests/load_tests.cpp) does **not** pick up new formats automatically. Add a synthetic document builder and timed parse if your format benefits from a linear smoke test.

### 5. Before you merge

Run `make verify` (normal tests plus ASan/UBSan binary), not only `make run-tests`.

## Coverage contract for new formats

Every new handler merged into `defaultRegistry()` is expected to satisfy these minimum test obligations:

1. **Parser/type coverage**
   - Positive tests for every scalar/composite type the format claims to support.
   - Negative tests for malformed syntax and boundary/error paths.
2. **Interaction coverage**
   - Participation in the cross-format conversion matrix in [`conversion_tests.cpp`](../tests/conversion_tests.cpp).
   - At least one native-source fixture family under `tests/test_data/<format>/` that is converted to every other destination format.
3. **Identity/pretty coverage**
   - Same-format `pretty` semantic round-trip and idempotence checks.
   - Emit-option checks when the format honors [`FormatEmitOptions`](../src/format_emit_options.hpp) (indentation/sorting if applicable).
4. **Efficiency/load coverage**
   - Add/extend [`load_tests.cpp`](../tests/load_tests.cpp) with at least one large synthetic workload for the new parser.
   - Include lightweight scaling guardrails (broad, CI-safe) where practical.

## Pitfalls

- **Lossy maps** — If your syntax cannot represent some `JsonElement` values, document it; cross-format tests may need narrower fixtures or format-specific expectations.
- **Identity conversion** — `pretty` must match what `parseToJson` accepts when round-tripping same-format CLI conversion.
- **Fixture drift** — Files on disk and [`json_matrix_fixtures.hpp`](../tests/json_matrix_fixtures.hpp) must stay aligned.
- **Naming** — Keep `FormatHandler::name` stable; it is user-facing in help text and tests.

## Quick reference links

| Topic | Location |
|--------|----------|
| Canonical type | [`document.hpp`](../src/document.hpp), [`json_parser.hpp`](../src/json_parser/json_parser.hpp) |
| Registry API | [`format_registry.hpp`](../src/format_registry.hpp) |
| Conversion pipeline | [`convertFormats()`](../src/format_registry.hpp) |
| Example format bundle | [`yaml_format.hpp`](../src/yaml_parser/yaml_format.hpp) |
| YAML tier‑A block subset | Documented in [README.md](../README.md) under parsers—spaces-only indent, no anchors/tags/block scalars (`\|`, `>`). |
| Shared YAML/TOML bridge core | [`flow_json_bridge.hpp`](../src/detail/flow_json_bridge.hpp) |
| Direct JsonElement + envelope example | [`ini_format.hpp`](../src/ini_parser/ini_format.hpp), [`ini_emit.cpp`](../src/ini_parser/ini_emit.cpp) |
