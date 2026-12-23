# Implementation Plan: Common patterns are labelled common, apart from near-copies (MG-3383)

**Branch**: `feat/spec-ahead-9` (spec ahead) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

With a declared background corpus, every match row of `studio screen` gains `classification` (common_pattern,
near_copy or no_hit) from how many of its shared 6-note sequences at least 2 background pieces hold, and names those
pieces. Hits and the outcome do not change. Without a background nothing changes.

## Technical Context

**Language/Version**: C++20, CMake presets
**Primary Dependencies**: src/analysis/originality_screen.cpp (background checks and document frequencies, lines
269-293 on main; match rows, lines 432-460); include/midigenesis/analysis/originality_screen.h (the background option comment)
**Testing**: new CTest `core.screen_common_label` (case `common_label` of tests/core_standalone/screen_modes_check.cpp,
registered in tests/screen_modes_core.cmake beside MG-1242's `core.screen_weighted`); `cli.r6_studio_screen`
(golden tests/fixtures/r6_screen/golden_screen.json, no background, unchanged)
**Constraints**: Qt-free core, offline, deterministic; no new option or command

## Constitution Check

- Honest measurement (VI): the label describes the declared background only, says so in its rule, and never removes a
  hit (pass).
- Qt-free core, synthetic fixtures only, no copied music (pass).
- Historical fixtures: golden_screen.json unchanged (pass).

## Design

| Piece | File | Change |
|-------|------|--------|
| Per-piece sequence sets | src/analysis/originality_screen.cpp | keep each background piece's gram set (label, set) next to `docFreq` |
| Shared sequences per row | same | when `weighted`, each Row keeps the distinct grams shared by its song line and reference line (the ones the overlap counts) |
| Classification | same | after the final hit flags (after the MG-3806 minimum-span rule), `m["classification"]` = {label, common_share (share of shared grams with df >= 2; 0 when none), sources (hit rows only: pieces holding >= 1 shared gram, label and count, at most 8 by count then label; empty on no_hit), sources_dropped, rule}; written only when `weighted` |
| Description and page | src/cli/studio/studio_screen.cpp (output description), docs/cli/README.md (`studio screen` rows) | name `classification`, the background list and that 2 and 0.8 are not calibrated |
| Test on the person's way | tests/core_standalone/screen_labels_cli_check.cpp (shared with MG-3382), tests/screen_modes_core.cmake | `cli.screen_common_label`: `studio screen` in process with a manifest background |
| Header note | include/midigenesis/analysis/originality_screen.h | one comment line: MG-3383 classification beside weighted_overlap |
| Test | tests/core_standalone/screen_modes_check.cpp, tests/screen_modes_core.cmake | case `common_label`: blues fixture (common_pattern, 3 sources), distinctive motif with one common 6-note opening (near_copy), a non-hit row (no_hit), hit flags and outcome equal with and without background; the planted fault "common when any shared sequence is common" is a patch file outside the repository; no background gives no classification key |

Test regex: `^(core\.screen_common_label|core\.screen_weighted|core\.screen_.*|core\.r6_screen|cli\.r6_studio_screen|backlog\.r8_360\..*|cli\.screen_common_label)$`.

## Complexity Tracking

None (about 2 h).
