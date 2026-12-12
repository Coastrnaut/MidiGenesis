# Implementation Plan: Absolute shared-run rule for short exact quotes

**Branch**: `feat/mg-1241-1245-screen` (group) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1243-mg-1243-absolute-shared-run-rule-for-short-exact-quotes/spec.md`

## Summary

In the one MG-669 report builder, compute for every (song line, reference line) pair the longest common run of exact
steps (pitch interval, inter-onset ticks, previous and current note length, all on a 480-per-quarter grid) with a
dynamic-programming longest-common-substring pass. Report `shared_run` {notes, beats} and `run_hit` on every match,
add rows for pairs whose run hits with zero n-gram overlap, publish `run_rule`, and let a run hit decide the outcome
too. The run's positions are kept for MG-1244 (passage location).

## Technical Context

**Language/Version**: C++20.  **Primary Dependencies**: mg_core analysis (`originality_screen`), `TimeMap`.
**Storage**: none.  **Testing**: `core.screen_shared_run` (case `shared_run`), `cli.screen_shared_run` (case
`shared_run`, fixtures `tests/fixtures/screen_modes/long_ref.mgl`, `quote_song.mgl`, `refs_long.json`); MG-669 golden
regenerated (adds `run_rule`, `shared_run`, `run_hit`).
**Target Platform**: Windows x64 of record; Linux/macOS CI.  **Project Type**: library + CLI.
**Performance Goals**: O(n*m) per pair; a 512-note reference against a 512-note line is about 0.26 M cells.
**Constraints**: offline, deterministic, Qt-free.  **Scale/Scope**: MG-669 limits unchanged.

## Constitution Check

I PASS (C++ only); II PASS (integer ticks, deterministic); III PASS (screen module only, no new n-gram code: a run is
a sequence comparison, not an n-gram set); IV PASS; V PASS (planted pass and fail per row). Re-check after design: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1243-mg-1243-absolute-shared-run-rule-for-short-exact-quotes/
├── plan.md  research.md  data-model.md  quickstart.md  contracts/shared-run.md  tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/originality_screen.h   # kScreenRunMinNotes, kScreenRunMinBeats, ScreenSource ppq use
src/analysis/originality_screen.cpp                 # exact steps, longest run, rows, outcome
tests/core_standalone/screen_modes_check.cpp        # case shared_run
tests/cli/studio/screen/screen_modes.cmake          # case shared_run
tests/fixtures/screen_modes/long_ref.mgl, quote_song.mgl, refs_long.json   # synthetic 64-bar reference and quote
tests/fixtures/r6_screen/golden_screen.json         # regenerated
```

**Structure Decision**: extend the shared screen files.

## Complexity Tracking

None.
