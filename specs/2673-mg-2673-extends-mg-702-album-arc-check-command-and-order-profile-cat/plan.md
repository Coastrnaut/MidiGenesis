# Implementation Plan: Album arc suggested order and recorded rerun (MG-2673)

**Branch**: `feat/r7-g144-album` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2673-mg-2673-extends-mg-702-album-arc-check-command-and-order-profile-cat/spec.md`

## Summary

`studio album arc` gains an opt-in `--suggest-order` flag. The MG-695 arc baseline in mg_core already walks every order
(exhaustive) or the seeded sample; it now also remembers the first order of the walk that reaches the best score
(`ArcBaseline::bestOrder`, album positions, never written by the core arc JSON). The CLI handler maps those positions to
track ids and adds `result.suggestion` only when the flag is given and a profile is chosen. A new CMake-script CTest,
`cli.album_arc_recorded_rerun`, records one scored execution, reruns it in a fresh project and compares bytes, and
re-asserts the 720 orders and the absent-profile exit.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang); CMake 3.25 scripts for the CLI test

**Primary Dependencies**: mg_core (album metrics, Qt-free); the studio CLI command registry (src/cli/studio)

**Storage**: none (read-only command; the test writes only into its CTest work folder)

**Testing**: CTest, `cmake -P` script against the real `midigenesis_ws` binary

**Target Platform**: Windows x64 (record), Linux and macOS CI

**Project Type**: CLI and core library

**Performance Goals**: unchanged; the walk already visits every compared order, remembering one vector adds O(n) per
new best

**Constraints**: offline, deterministic; existing outputs and goldens byte-identical without the flag; mg_core stays
Qt-free

**Scale/Scope**: up to 8 tracks exhaustive (40,320 orders), 10,000 samples above

## Constitution Check

- I Native toolchains: C++/CMake only, no new language. PASS.
- II Offline, deterministic core: no network; the suggestion follows the existing deterministic walk and seed. PASS.
- III Modular engines: change stays inside the album metrics module and its CLI row. PASS.
- IV MIDI correctness: no MIDI written or changed. PASS.
- V Proportionate verification: one new focused CTest plus the existing MG-702 tests. PASS.
- VI Honest claims: the suggestion is labelled advisory, best of the orders compared (sample when sampled), never a
  quality judgement. PASS.
- VII Provenance and privacy: synthetic fixtures only. PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2673-mg-2673-extends-mg-702-album-arc-check-command-and-order-profile-cat/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/studio-album-arc-suggestion.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/composer/album_metrics.h   # ArcBaseline gains bestOrder (positions)
src/composer/album_metrics.cpp                 # arcBaseline records the first best order of the walk
src/cli/studio/studio_album_arc.cpp            # --suggest-order -> result.suggestion; catalogue schema
tests/r6/album_arc/album_arc_recorded_rerun.cmake  # new cli.album_arc_recorded_rerun
tests/cli/CMakeLists.txt                       # registers the new test
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # row for the new cli test if the core filter drops it
tests/resources/generated/reference/interfaces/interface-index.json  # regenerated (new parameter)
```

**Structure Decision**: extend the existing MG-702 files; no new module. `studio_album_arc.cpp` is an album-only file
(not shared with slot 3's studio batch work).

## Complexity Tracking

None.
