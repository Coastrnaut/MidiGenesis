# Implementation Plan: A local match is reported with its maximum run and places, under the global threshold (MG-3382)

**Branch**: `feat/spec-ahead-9` (spec ahead) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The combined mode of `studio screen` gains `local_summary`: per reference the global top-line value against its
threshold, a status, the maximum run, the number of places, the total equal notes and the listed places. The span
finder already builds every reference's passages; it keeps per-reference counts for the summary. Nothing else changes.

## Technical Context

**Language/Version**: C++20, CMake presets
**Primary Dependencies**: mg_core screen (include/midigenesis/analysis/originality_spans.h, src/analysis/originality_spans.cpp
`findSpans`, include/midigenesis/analysis/originality_screen.h, src/analysis/originality_screen.cpp combined branch)
**Testing**: CTest `core.screen_local_summary` (new case `local_summary` of tests/core_standalone/screen_modes_check.cpp,
registered in tests/screen_modes_core.cmake); existing `core.screen_*`, `backlog.r8_360.*`, `cli.*screen*` goldens
**Constraints**: Qt-free, offline, deterministic; modes top and all_voice and the bundle's originality_screen.json
byte-identical

## Constitution Check

- Honest measurement (VI): the summary states the global value and the local passages side by side; it makes no
  judgement (the screen's own statement kept) (pass).
- Qt-free core (pass). Historical fixtures: only the combined-mode report gains a key; its goldens, if any, are named
  in the commit (pass).

## Design

| Piece | File | Change |
|-------|------|--------|
| Per-reference counts | include/midigenesis/analysis/originality_spans.h, src/analysis/originality_spans.cpp | `SpanReport::perSource` (one entry per reference: passages found, total equal notes, the maximum run and the listed places as JSON); filled in the loop over `kept` before the 64-entry cap |
| Summary | src/analysis/originality_screen.cpp (combined branch) | `local_summary` from `perSource` and, per source, the largest `overlap` of its match rows (0 with the note "no top-line rows" when none) against the report threshold and status; status rule of FR-002; statement line of FR-004 |
| Description and page | src/cli/studio/studio_screen.cpp (output description), docs/cli/README.md (`studio screen` rows) | name `--mode combined` and `local_summary` |
| Test on the person's way | tests/core_standalone/screen_labels_cli_check.cpp (new), tests/screen_modes_core.cmake | `cli.screen_local_summary`: `studio screen --mode combined` in process on files, with a passage that has one changed note |
| Test | tests/core_standalone/screen_modes_check.cpp, tests/screen_modes_core.cmake | case `local_summary`: one-motif song (status local_under_global, maximum run 8), R1 eight disjoint 8-quarter passages vs R2 one 64-note passage ((8,8,64) vs (64,1,64)), tempo-scaled copy (0.8 durations) found, global_and_local and global_only and no_local_match cases; planted fault "total only" is a patch file outside the repository (the run is taken from the total) |

Test regex: `^(core\.screen_.*|core\.r6_screen|cli\.r6_studio_screen|backlog\.r8_360\..*|cli\.screen_local_summary)$`.

## Project Structure

Only the files in the Design table change. The command catalog (generated) gains the new text of the description.

## Complexity Tracking

None (about 2 h).
