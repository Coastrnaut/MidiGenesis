# Implementation Plan: Lane codes everywhere, --hook selectors, occurrences list (MG-3748)

**Branch**: `feat/mg-3748-3752-cli-chart-ux` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3748-mg-3748-cli-lane-hook-selectors/spec.md`

## Summary

Resolve lane codes and hook selectors in a small Qt-free helper next to the occurrence lock (mg_core, `src/mgl/occurrence_lock.cpp`), and use it from `occurrences lock` and a new `occurrences list` subcommand in `src/cli/main.cpp`. The lock format and `makeLock` stay unchanged: the CLI turns selectors into logical ids and a lane code into its track name before calling it.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: mg_core only (chart dialect tables, MIDI note events, time map); no Qt, no network

**Storage**: Files: the existing sidecar JSON, an optional exported MIDI file, the lock JSON output

**Testing**: CTest CMake-script test `cli.occurrence_selectors` on the committed synthetic fixture; existing `cli.occurrence_lock`

**Target Platform**: Windows x64 (record), Linux and macOS dev

**Project Type**: CLI over a Qt-free core library

**Performance Goals**: A list or lock over a 1 MB sidecar finishes in under 1 s

**Constraints**: Deterministic output; byte-identical locks for code and name; no change to `mg.chart.occurrence-lock/1`

**Scale/Scope**: Sidecars up to 64 MiB (current read cap); up to 4096 selector items

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I Native toolchains: C++/CMake only, no new language. PASS
- II Local-first, deterministic core: the helper lives in mg_core, Qt-free, offline, no clock or randomness. PASS
- III Modular engines: CLI-only surface change; the lock module keeps its API. PASS
- IV Verified MIDI correctness: bars read from the exported MIDI whose SHA-256 must match the sidecar. PASS
- V Proportionate verification: one targeted CLI test plus the existing lock test. PASS
- VI Honest claims: no quality claims. PASS
- VII Provenance and privacy: planted synthetic fixture only; no delivered songs or per-title data. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3748-mg-3748-cli-lane-hook-selectors/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/cli-occurrences.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/mgl/occurrence_lock.h   # resolveSidecarLane, selectHooks, occurrence rows view
src/mgl/occurrence_lock.cpp                  # their implementation (Qt-free)
src/cli/main.cpp                             # occurrences lock (codes, selectors, --midi), occurrences list, usage
tests/cli/occurrence_selectors.cmake         # new CLI test (AC-1..AC-3)
tests/cli/CMakeLists.txt                     # registers cli.occurrence_selectors
tests/cli/occurrence_lock.cmake              # unknown lead lane now exits 2 (MG-3749)
```

**Structure Decision**: Single project; core helper plus CLI wiring.

## Complexity Tracking

No constitution violations.
