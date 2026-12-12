# Implementation Plan: Explicit error convention, one exit-code table and no-throw helpers

**Branch**: `round8/mg-1023-1027-errors-helpers` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1023-mg-1023-explicit-error-convention-exit-code/spec.md`

## Summary

Add three small header-only, Qt-free headers under `include/midigenesis/core/` (the include folder that both
`mg_platform` and `mg_core` export, so `mg_ledger` can include them without linking mg_core):

- `errors.h`: the written convention, the registry of helper error codes (`io`, `json`, `proc` families, 11 codes) and
  no-throw helpers (`makeError`, `inFamily`, `withContext`, `valueOr`, `isWellFormedCode`, `isRegistered`).
- `exit_codes.h`: the canonical exit-code table (0..10, number and meaning key) as `constexpr` data, a
  `constexpr` lookup, an agreement function used by the unit test, and the documented repository-checker table
  (0 ok, 1 defects, 2 error) as a separate named table.
- `text.h`: ASCII string helpers (`asciiLower`, `trim`, `split`, `join`, `replaceAll`, `crlfToLf`).

The existing tables then refer to the canonical one: the studio `ExitCode` enumerators take their values from it;
`ws_cli.h`, `param_parse.h`, `mgl/exit_codes.h`, `tools/evidence/cli.h` and `tools/repo_check/repo_check.h` gain
`static_assert`s (numbers and meaning keys) and no value changes. Two boundary mappings are added header-only:
`tools/evidence/error_map.h` (`fromHelperError` builds an `EvidenceError` without throwing) and
`exitForHelperError` in `repo_check.h`. A new unit-test program `tests/core/util/errors_text_check.cpp` registers
`core.util_errors`, `core.util_text`, `core.util_exit_table_agree` and `core.util_error_boundaries`. Seven local string
copies in `src/mgl` and `src/mcp` move to `text.h` after a byte-identity review.

No new CMake target, no new library source file and no edit of `src/CMakeLists.txt` (S6) or of `tools/ledger` (S2).

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang/Apple Clang on the dev platforms)

**Primary Dependencies**: standard library only (`<array>`, `<string>`, `<string_view>`, `<vector>`);
`include/midigenesis/core/result.h` (existing, header-only)

**Storage**: N/A

**Testing**: one CTest program in the `mg_core_tests` runner (`mg_test_program`), hand-written expectations; existing
`core.r6_studio_exit_codes`, `core.r6_exit_table_unified`, catalog and MGL CLI tests stay unchanged

**Target Platform**: Windows x64 (record), Linux x64 and macOS arm64 (dev); no platform-specific code

**Project Type**: shared library headers and command-line tool boundaries

**Performance Goals**: none (no timing measured; paid window)

**Constraints**: Qt-free and network-free; header-only (no target edits); no change to any exit number, error code
string, help text, catalog output or fixture hash; RC1 paths (`tools/evidence/poll`, `real_validation`,
registered-run rules) not edited

**Scale/Scope**: 3 new headers, 1 new boundary header, 6 edited headers (static_asserts / enum initialisers), 7 call
sites in `src/` moved to `text.h`, 1 new test file and its registration

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I Native toolchains: C++20 headers, no platform macro, builds on all three platforms. PASS
- II Local-first, offline, deterministic core: no I/O, no network, no Qt in the new headers; Qt-free guards
  (`governance.qt_free_core`, configure link check) unchanged. PASS
- III Modular engines: helpers are additive; existing callers keep compiling; boundary mappings are opt-in. PASS
- IV Verified MIDI correctness: no MIDI code path changes; the moved string helpers are byte-identical (FR-010),
  covered by the existing MGL and MCP tests. PASS
- V Test-first, evidence-backed: unit tests with hand-written expectations and planted mismatches are written before
  the headers are used (tasks order); the agreement check is both compile-time and run-time. PASS
- VI Honest quality: SC numbers are counts of checked items, no timing claim. PASS
- VII Provenance and privacy: `withContext` takes only a path or field name; the convention forbids secrets in
  messages (FR-004). PASS
- Scope: no ledger edit, no gated spec, shared-file orders respected (S9: MG-1023 is the first writer of
  `tools/evidence/**`, only `cli.h` static_asserts and the new `error_map.h`; S6/S2 untouched). PASS

Post-design re-check (after Phase 1): unchanged, all PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1023-mg-1023-explicit-error-convention-exit-code/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   └── errors-exit-text.md
├── checklists/
└── tasks.md            (/speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/core/
├── errors.h            NEW  convention, registry, no-throw helpers
├── exit_codes.h        NEW  canonical exit table, repo_check table, agreement function
└── text.h              NEW  ASCII string helpers
include/midigenesis/mgl/exit_codes.h   static_asserts on CliExit (values unchanged)
src/cli/studio_core.h                   ExitCode enumerators initialised from mg::exitcode constants
src/cli/param_parse.h                   static_asserts
src/cli_ws/ws_cli.h                     static_asserts
src/mgl/{parser,fixits,editor,diagnostic_census}.cpp   local lower/replaceAll -> text.h (after review)
src/mcp/{tool_registry,host_config,inspection_tools}.cpp local lower -> text.h (after review)
tools/evidence/cli.h                    static_asserts (values unchanged)
tools/evidence/error_map.h              NEW  fromHelperError (header-only, unused by existing commands)
tools/repo_check/repo_check.h           comment, static_asserts, exitForHelperError
tests/core/util/errors_text_check.cpp   NEW  unit tests
tests/core/CMakeLists.txt               registration of the four tests (append)
```

**Structure Decision**: header-only additions in the shared include folder, so no target, library source list or
shared CMake file (S2, S6) changes; the only CMake edit is the test registration appended to `tests/core/CMakeLists.txt` (append-only; the S7
layout moves, first writer MG-1014, carry it along).

## Complexity Tracking

No constitution violations.
