# Implementation Plan: Sections of an imported song are covered by the CAP-0220 section estimate

**Branch**: `feat/spec-ahead-4` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Coverage-only feature. AC-7 and AC-8 of CAP-0220 are merged into AC-3, which MG-1602 delivered with
`backlog.cap_0220.ac03_import_sections_and_chord_map` (tests/workspace_import.cmake:27, `song_open_check estimate`). The work traces both lines to
named checks of `estimate()` in tests/core_standalone/song_open_check.cpp:463, proves the test fails on a planted fault in the section estimate, and
records the trace in data-model.md. No product, test or CMake change.

## Technical Context

**Language/Version**: C++20 (read only) | **Primary Dependencies**: mg_core (Qt-free) | **Storage**: none changed
**Testing**: CTest, regex `^backlog\.cap_0220\.ac03_import_sections_and_chord_map$` (PASS_REGULAR_EXPRESSION `song_open_check: [a-z_]+ OK`)
**Target Platform**: Windows x64 (runs of record), Linux and macOS CI | **Project Type**: desktop app plus CLI
**Performance Goals**: n/a (test TIMEOUT 120 s) | **Constraints**: offline; no provider calls or spend | **Scale/Scope**: 1 existing test, 0 new files

## Code read

- src/midi/song_open.cpp:150-157: with `options.estimate`, `analysis::estimateImportedForm(opened.song)` runs and the import notes
  `import.sections_estimated` (kSectionsEstimated) or `import.not_estimated`.
- src/analysis/import_estimate.cpp:219-236 `estimateSections`: finds parts by activity, then pitches; the same music for 16 or more bars is cut into
  8-bar blocks; labels are a letter plus a running number (A1, B1, A2); each section's bars run to the next start.
- tests/core_standalone/song_open_check.cpp:463-503: three sections at bars 1, 9, 17 labelled A1, B1, A2; the report has kSectionsEstimated; the same
  file gives the same song; without the estimate no sections and no "estimated" text; with markers the sections are the markers'.

## Constitution Check

- Qt-free core: untouched. PASS. Stored projects replay unchanged (no format change; the no-estimate import is held by lines 485-491). PASS.
- Offline: the test makes no provider call. PASS. No metric registry rows. PASS. Post-design: PASS.

## Project Structure

```text
specs/1605-mg-1605-song-import-musician-create-cap-0220-part-6/
├── plan.md, research.md, data-model.md (coverage table), quickstart.md, contracts/coverage.md, tasks.md
```

No source files change. The planted fault (a local edit of src/analysis/import_estimate.cpp) is never committed.

## Complexity Tracking

None. Estimate: under 1 h; no split.
