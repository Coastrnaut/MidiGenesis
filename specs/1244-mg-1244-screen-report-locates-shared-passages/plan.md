# Implementation Plan: Screen report locates shared passages

**Branch**: `feat/mg-1241-1245-screen` (group) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1244-mg-1244-screen-report-locates-shared-passages/spec.md`

## Summary

The MG-1243 run search already finds, per (source line, song track), the longest exact run and the index of its first
note in both lines. Keep the song line index with it, and write per match a `passage`: song and reference track, first
tick, end tick and 1-based bars from each song's own meter map (the candidate's `timeMap`; the source's whole song
when it is known, else a 480-per-quarter 4/4 map). A match without a run of two notes says `located: false` with its
reason.

## Technical Context

**Language/Version**: C++20.  **Primary Dependencies**: mg_core analysis (`originality_screen`), `TimeMap::tickToBar`.
**Storage**: none.  **Testing**: `core.screen_passage` (case `passage`), `cli.screen_passage` (case `passage`, MG-1243
fixtures `quote_song.mgl`, `refs_long.json`); MG-669 golden regenerated (adds `passage`).
**Target Platform**: Windows x64 of record; Linux/macOS CI.  **Project Type**: library + CLI.
**Performance Goals**: no new search; a constant amount of work per match.
**Constraints**: offline, deterministic, Qt-free.  **Scale/Scope**: MG-669 limits unchanged.

## Constitution Check

I PASS; II PASS (integer ticks); III PASS (reuses the MG-1243 run, no new detector); IV PASS; V PASS (planted pass and
fail per row, swapped-label control). Re-check after design: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1244-mg-1244-screen-report-locates-shared-passages/
├── plan.md  research.md  data-model.md  quickstart.md  contracts/passage.md  tasks.md
```

### Source Code (repository root)

```text
src/analysis/originality_screen.cpp            # song line index in the run, passage per match
src/cli/studio/studio_screen.cpp               # output schema description of matches[].passage
tests/core_standalone/screen_modes_check.cpp   # case passage
tests/cli/studio/screen/screen_modes.cmake     # case passage
tests/fixtures/r6_screen/golden_screen.json    # regenerated
```

**Structure Decision**: extend the shared screen files.

## Complexity Tracking

None.
