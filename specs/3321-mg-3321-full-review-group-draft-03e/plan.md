# Implementation Plan: MG-3321 Instrument request realised or fallback named

**Branch**: `feat/r7-g096-studio-cli` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A new Qt-free reader finds instrument names in a prompt (catalogued and known-uncatalogued), binds each to a part, and the
offline planner gives that part's track the catalogued instrument. After composing, an instrument report compares the
program each part's track plays with the program wanted and names realised or the fallback with its reason.
`midigenesis generate --prompt` prints one line per entry.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (ai, theory instrument catalogue, export gmProgramName) |
**Storage**: none (printed only) | **Testing**: `mg_core_tests instrument_request_check`; CLI tests on `midigenesis generate` |
**Target Platform**: Windows x64 (Linux/macOS dev) | **Project Type**: library + CLI | **Constraints**: offline; Round1 untouched;
prompts without names byte-identical | **Scale/Scope**: 1 header + 1 source, small hooks in ai.cpp and the CLI, 1 check, 4 CTest rows

## Constitution Check

- Qt-free core: new code in src/ai (mg_core); gmProgramName is in mg_core export. PASS.
- Offline: no provider object on this path. PASS.
- Fixtures: no golden prompt contains a name of FR-001 (grep of tests/ for `--prompt` and `compilePrompt(` with the names: none; tests/fixtures/song_start/empty-start.json lists instruments in a composer brief, a different reader). PASS.
- Interfaces: no new command, flag, MCP tool or schema literal; one new printed line kind. PASS.

## Project Structure

```text
include/midigenesis/ai/instrument_requests.h   InstrumentRequest, InstrumentEntry, instrumentRequestsInPrompt, instrumentReport, instrumentEntryLine
src/ai/instrument_requests.cpp                 reader, report, line
include/midigenesis/ai/ai.h                    ConstraintSet::instrumentRequests
src/ai/ai.cpp                                  compilePrompt fills it (Current grammar); promptReading lists it; planFromConstraints applies it
src/cli/main.cpp                               generate --prompt prints the lines after the preset lines
tests/core_standalone/instrument_request_check.cpp   AC-1, AC-2, planted faults, byte-identity
tests/core/CMakeLists.txt                      backlog.mg3321.ac01_requested_instrument_realised, backlog.mg3321.ac02_fallback_named
tests/cli/CMakeLists.txt                       cli.mg3321.instrument_realised_line, cli.mg3321.instrument_fallback_line
```

**Structure Decision**: an own reader file keeps the shared prompt compiler change to a few lines (slots 2 and 6 also edit
the prompt readers; the shared file is src/ai/ai.cpp: compilePrompt, promptReading, planFromConstraints).

## Complexity Tracking

None.
