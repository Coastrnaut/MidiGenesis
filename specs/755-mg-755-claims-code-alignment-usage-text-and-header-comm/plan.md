# Implementation Plan: Claims-code alignment: usage text and header comment

**Branch**: `feat/mg-674-755-checks-and-bench` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/755-mg-755-claims-code-alignment-usage-text-and-header-comm/spec.md` (MG-755, R6-248)

## Summary

Two text fixes and two tests. (1) The top-level `midigenesis_ws` usage in `src/cli_ws/ws_cli.cpp` lists
`album show|set|add-track|sequence|check|history|export`; `metrics` (implemented since MG-630 and listed by
`albumUsage`) is missing (RP-168 N9). Add it. (2) The comment on `metricCatalog()` in
`include/midigenesis/analysis/analysis.h` says `>= 30 named metrics`; the catalogue has 39 and the rest live in the
metric registry (`metricRegistry()`, `metric_registry.h`) (RP-168 N10). State the exact count and name the registry.
Pin both: `cli.r6_ws_album_usage_verbs` runs the built `midigenesis_ws` and compares the verb sets of the two usage
texts (and runs `album <verb> --help` per verb); `core.r6_metric_catalog_comment` reads the header comment and
compares its number with `metricCatalog().size()`. Both tests self-check their comparison on doctored text.

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64)

**Primary Dependencies**: mg_core (analysis catalogue) for the core test; the built `midigenesis_ws` (Qt, cli_ws) for the CLI test, driven through a Qt-free check program

**Storage**: none (the core test reads the committed header file)

**Testing**: CTest `cli.r6_ws_album_usage_verbs` (tests/cli/CMakeLists.txt, only when `midigenesis_ws` is built) and `core.r6_metric_catalog_comment` (tests/core/CMakeLists.txt, every preset incl. core-only)

**Target Platform**: Windows x64

**Project Type**: CLI text + header comment + tests

**Performance Goals**: each test under 30 s

**Constraints**: no behaviour change; mg_core unchanged in code; offline

**Scale/Scope**: 8 album verbs; 39 catalogue metrics

## Constitution Check

- I Native Windows toolchain: MSVC + CMake presets. PASS.
- II Offline deterministic core: no core code change (comment only); test reads a file and the catalogue. PASS.
- III Modular engines: untouched. PASS.
- IV MIDI correctness and locks: untouched. PASS.
- V Test-first: both tests are registered and fail before the fixes (usage lacks `metrics`; comment says `>= 30`). PASS.
- VI Honest claims: the change makes the text match the code (C18-R1, C13-R1). PASS.
- VII Provenance/MIT: unchanged. PASS. Privacy: logs hold usage text and numbers only. PASS.

Post-design re-check: unchanged, PASS.

## Design

### Usage text

`midigenesis_ws album show|set|add-track|sequence|check|metrics|history|export DIR ...` (order as in `albumUsage`).

### Header comment

`const std::vector<MetricInfo>& metricCatalog();  // the 39 named metrics of the baseline catalogue; the metric registry (metricRegistry(), metric_registry.h) holds every registered metric`
Contract: [contracts/claims-text.md](contracts/claims-text.md).

### `cli.r6_ws_album_usage_verbs` (tests/r6/claims_code/ws_album_usage_verbs_check.cpp)

Qt-free check program in mg_core_tests (pattern of MG-834 `compose_rounds_run_check.cpp`, `_popen`). Args:
`<midigenesis_ws>`. Runs `midigenesis_ws` (no arguments; stdout+stderr), finds the line containing
`midigenesis_ws album ` and parses the `a|b|c` token after `album`; runs `midigenesis_ws album` and collects the second
word after `midigenesis_ws album` on each usage line. Compares the sets (both non-empty), prints both, runs
`album <verb> --help` per verb requiring exit 0. Self-check: the comparison function on a doctored top-level line
without `metrics` must report `metrics` missing. Prints `r6_ws_album_usage_verbs_check: OK`. Environment: Qt bin on
PATH (as for the other `midigenesis_ws` tests).

### `core.r6_metric_catalog_comment` (tests/r6/claims_code/metric_catalog_comment_check.cpp)

Args: `<include/midigenesis/analysis/analysis.h>`. Finds the line declaring `metricCatalog()`, takes its `//`
comment, requires exactly one integer in it, requires the text `metric registry`, compares the integer with
`metricCatalog().size()`. Self-checks on doctored comments (`>= 30`-style wrong count, no number, no registry name)
must each fail. Prints `r6_metric_catalog_comment_check: OK`.

## Assumptions

- The album usage (`albumUsage`) is the reference list; the `--help` run proves each listed verb is implemented.
- The doctored negative cases run inside the test programs (no separate failing test registration).
- Evidence: the two test logs (command, exit code, log sha256, revision) under `.autonomy/evidence/MG-755/`.
- Agents build Release only (CLAUDE.md B6); the lead gate builds core-release, which proves the core stays Qt-free.

## Known issues

- Analyze (LOW K1): the preamble asks agents for a core-release build; CLAUDE.md B6 leaves core builds to the lead gate and CI.
- Analyze (MEDIUM F1, fixed): plan now says the comment holds exactly one integer, as FR-004.

## Project Structure

```text
src/cli_ws/ws_cli.cpp
include/midigenesis/analysis/analysis.h
tests/r6/claims_code/ws_album_usage_verbs_check.cpp
tests/r6/claims_code/metric_catalog_comment_check.cpp
tests/cli/CMakeLists.txt, tests/core/CMakeLists.txt (registration)
```
