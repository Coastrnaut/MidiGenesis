# Implementation Plan: a stale-context conflict names its bars to the person (MG-4933)

**Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

The full song keeps the whole job report of each range instead of its outcome and code. One function makes the missing part from it,
with the other part's name and the shared bars. The shared text and JSON writers use them when they are there.

## Technical Context

C++20, `mg_core` only (Qt-free): `src/orchestration/full_song_workflow.cpp`, `src/orchestration/song_outcome.cpp`. No new storage, no
provider. Test: `core.full_song_missing_parts` (scripted mocks, nothing sent).

## Constitution Check

- Qt-free core: yes. PASS.
- Stored reports keep their form: new fields only for a stale conflict, none otherwise. PASS.
- New words for the person: a default that waits for the owner. PASS with that note. After the design: unchanged.

## Design

1. `MissingPart` gets `clashWith` (track name, "" when none) and `clashBars` (1-based, ascending).
2. `missingPartOf(window, section, job, windows)` in song_outcome.cpp gives reason, code and, for `context_stale`, the two fields. The other
   part's track comes from its window key.
3. `recordMissingParts` uses it; `ends` keeps `JobReport` by key.
4. `partLines` groups by the other part too and says "it clashes with <part> in bars <ranges>"; `partsJson` writes `clash_with` and
   `clash_bars` only when there are bars.
5. docs/cli/README.md shows the line.

Callers: `runFullSongWorkflow` -> `recordMissingParts`; the lines are printed by the compose command and `song.compose_draft`.
