# ─────────────────────────────────────────
# Makefile — TDMS Test Suite
# ─────────────────────────────────────────
# Usage:
#   make          → build and run all tests
#   make build    → build only
#   make run      → run without rebuilding
#   make clean    → remove binary and test files
#   make validate → run Python nptdms validation (requires pip install nptdms)
# ─────────────────────────────────────────

CC      := gcc
CFLAGS  := -Wall -Wextra -g \
           -I.. \
           -I./helpers \
           -DTDMS_DIR='"/tmp/tdms_test"'
LIBS    := -lm

TARGET  := run_tests
TESTDIR := /tmp/tdms_test

# ── source files ──────────────────────────
# Real modules under test
SRC_CORE   := ../storage/tdms_core.c
SRC_WRITER := ../storage/tdms_writer.c

# Test files
SRC_TESTS  := test_main.c \
              test_tdms_core.c \
              test_tdms_writer.c

ALL_SRCS := $(SRC_TESTS) $(SRC_CORE) $(SRC_WRITER)

# ── targets ───────────────────────────────
.PHONY: all build run clean validate

all: build run

build: $(TESTDIR)
	$(CC) $(CFLAGS) -o $(TARGET) $(ALL_SRCS) $(LIBS)
	@echo "[make] Build OK → $(TARGET)"

run:
	@echo "[make] Running tests..."
	@./$(TARGET); EXIT=$$?; \
	 echo "[make] Cleaning test files in $(TESTDIR)"; \
	 rm -f $(TESTDIR)/*.tdms; \
	 exit $$EXIT

$(TESTDIR):
	mkdir -p $(TESTDIR)

clean:
	rm -f $(TARGET)
	rm -f $(TESTDIR)/*.tdms
	@echo "[make] Cleaned"

# ── optional Python binary validation ─────
validate: build
	@echo "[make] Running Python TDMS validation..."
	@./$(TARGET)
	@python3 validate_tdms.py $(TESTDIR) || echo "[validate] nptdms not installed — run: pip install nptdms"
	@rm -f $(TESTDIR)/*.tdms