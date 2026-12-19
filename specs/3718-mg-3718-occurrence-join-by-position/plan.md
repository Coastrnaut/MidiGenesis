# Implementation Plan: occurrence join by position, and a hook gate that is always measured

**Branch**: `feat/mg-3716-3718-v4-gates` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3718-mg-3718-occurrence-join-by-position/spec.md`

## Summary

A position matcher in the occurrence module pairs the notes of two exported MIDI files per lane by onset and duration
(each within ticks-per-quarter / 8). `occurrences join --by-position` uses it to write an mg.occurrences.join/1 document
without a trace, which `occurrences lock-check` reads unchanged. `target check` uses the same matcher to measure v1's hook
notes against v4 when no lock-check record is given; the hook comes from `--hook-lock` or the plan's `hook` key, and with
no definition at all the hook gate fails "hook not measured" (research 16a). The section 9 harness (`editGates`) only
measures the hook when it is given notes.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: mg_core (mgl occurrences, midi note events, analysis v4 target); CLI in src/cli; no Qt in core

**Storage**: reads sidecar JSON, MIDI and chart files; writes the join with `--out` (refuses an existing file) or stdout

**Testing**: CTest `analysis.fault_hook_measured` (mg_core_tests `v4_target_check hook`), `cli.occurrences_join_position`
(CMake script on the MG-3716 gate-matching fixtures), updated `cli.fault_check`; regression guards `analysis.fault_*`,
`cli.occurrence_lock`, `cli.midi_export_occurrences`

**Target Platform**: Windows x64 of record; Linux and macOS development platforms

**Project Type**: library + CLI

**Performance Goals**: matching is quadratic per lane (a few thousand notes at most); a join or check stays near a second

**Constraints**: Qt-free core; deterministic byte-identical output; join and lock schemas unchanged (new fields only);
graded CHART terms and every other gate unchanged

**Scale/Scope**: 7 source/header files, 3 test files, 1 CLI doc

## Constitution Check

- I. Native toolchains: C++ and CMake only. Pass.
- II. Local-first, deterministic core: no network; fixed pairing order (onset, duration, pitch, index). Pass.
- III. Modular engines: the matcher lives in `mg::chart` occurrences; target check only calls it. Pass.
- IV. Verified MIDI correctness: positions come from the exported SMF the sidecar names by sha256. Pass.
- V. Proportionate verification: planted and CLI tests for each requirement; v1 rescoring unchanged. Pass.
- VI. Honest quality claims: a hook gate can no longer pass unmeasured. Pass.
- VII. Provenance and license: synthetic fixtures only. Pass.

Post-design re-check: unchanged, all pass. Governance note: FR-006 changes the locked gate's behaviour; owner approval is
required before merge to main (owner card with MG-3716).

## Project Structure

### Documentation (this feature)

```text
specs/3718-mg-3718-occurrence-join-by-position/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/occurrences-join-position.md, contracts/target-hook-gate.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/mgl/occurrences.h      PositionNote, PositionMatch, positionNotes, matchByPosition,
src/mgl/occurrences.cpp                    positionTolerance, joinByPosition
src/cli/main.cpp                           occurrences join --by-position (option table, usage, handler)
include/midigenesis/analysis/v4_target.h   SongInput positions/ppq/chartText/dialect; Plan hookLead/hookIds;
src/analysis/v4_target.cpp                 CheckInputs hookNotes/hookSource/hookLockSha256; hookFromIds, hookFromLock,
                                           measuredHook; parentRows requires the hook for checkTarget only
src/cli/target_cli.cpp                     --hook-lock; plan hook ids resolved against v1
tests/analysis/v4_target_check.cpp         hook case; existing cases given a measured hook
tests/analysis/CMakeLists.txt              analysis.fault_hook_measured
tests/cli/occurrences_join_position.cmake  new CLI test; tests/cli/CMakeLists.txt registers it
tests/cli/fault_check.cmake                plan hook; no-hook check fails
docs/cli/README.md                         command and hook rule
```

**Structure Decision**: extend existing modules; no new library or target.
