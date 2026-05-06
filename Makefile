CXX      ?= clang++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -g

LDFLAGS  ?=

VERSION  := $(shell head -n1 VERSION 2>/dev/null | tr -d '\n\r')
ifeq ($(VERSION),)
  VERSION := 0.1.0
endif
CPPFLAGS += -DX_PARSER_VERSION=\"$(VERSION)\"

PREFIX   ?= /usr/local
BINDIR   ?= $(PREFIX)/bin

BIN_DIR := bin

APP_SRCS := \
  src/main_app.cpp \
  src/cli.cpp \
  src/format_registry.cpp \
  src/ini_parser/ini_emit.cpp \
  src/ini_parser/ini_parser.cpp \
  src/lexer.cpp \
  src/argument_parser/argument_parser.cpp \
  src/json_parser/json_parser.cpp \
  src/yaml_parser/yaml_parser.cpp \
  src/yaml_parser/yaml_block.cpp \
  src/yaml_parser/yaml_emit.cpp \
  src/toml_parser/toml_emit.cpp \
  src/toml_parser/toml_parser.cpp \
  src/xml_parser/xml_parser.cpp

TEST_SRCS := \
  tests/main.cpp \
  tests/tests.cpp \
  tests/load_tests.cpp \
  tests/conversion_tests.cpp \
  tests/cli_tests.cpp \
  src/cli.cpp \
  src/format_registry.cpp \
  src/ini_parser/ini_emit.cpp \
  src/ini_parser/ini_parser.cpp \
  src/lexer.cpp \
  src/argument_parser/argument_parser.cpp \
  tests/argument_parser/argument_parser_tests.cpp \
  src/json_parser/json_parser.cpp \
  tests/json_parser/json_parser_tests.cpp \
  src/xml_parser/xml_parser.cpp \
  tests/xml_parser/xml_parser_tests.cpp \
  src/yaml_parser/yaml_parser.cpp \
  src/yaml_parser/yaml_block.cpp \
  src/yaml_parser/yaml_emit.cpp \
  tests/yaml_parser/yaml_parser_tests.cpp \
  src/toml_parser/toml_emit.cpp \
  src/toml_parser/toml_parser.cpp \
  tests/toml_parser/toml_parser_tests.cpp \
  tests/ini_parser/ini_parser_tests.cpp

.PHONY: all x-convert test tests asan release run-tests verify check clean install uninstall

all: x-convert

x-convert: $(BIN_DIR)/x-convert

$(BIN_DIR)/x-convert: $(APP_SRCS) | $(BIN_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(APP_SRCS) -o $@ $(LDFLAGS)

test: $(BIN_DIR)/test

tests: test

$(BIN_DIR)/test: $(TEST_SRCS) | $(BIN_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(TEST_SRCS) -o $@ $(LDFLAGS)

release:
	$(MAKE) clean
	$(MAKE) x-convert test CXXFLAGS="-std=c++17 -Wall -Wextra -Wpedantic -O2 -DNDEBUG"

asan: CXXFLAGS += -O1 -fsanitize=address,undefined -fno-omit-frame-pointer
asan: $(BIN_DIR)/test_asan

$(BIN_DIR)/test_asan: $(TEST_SRCS) | $(BIN_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(TEST_SRCS) -o $@ $(LDFLAGS)

run-tests: test
	$(BIN_DIR)/test

verify: x-convert test asan
	$(BIN_DIR)/test
	$(BIN_DIR)/test_asan
	$(BIN_DIR)/x-convert --version >/dev/null

check: verify

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

clean:
	rm -rf $(BIN_DIR)

install: x-convert
	install -d $(DESTDIR)$(BINDIR)
	install -m 755 $(BIN_DIR)/x-convert $(DESTDIR)$(BINDIR)/

uninstall:
	rm -f $(DESTDIR)$(BINDIR)/x-convert
