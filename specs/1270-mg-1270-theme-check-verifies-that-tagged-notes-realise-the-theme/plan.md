# Implementation Plan: Theme check verifies that tagged notes realise the theme

**Branch**: `feat/b1000-metrics-2` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1270-mg-1270-theme-check-verifies-that-tagged-notes-realise-the-theme/spec.md`

## Summary

Compare the notes tagged with a theme with the steps of the theme, per section. Report tagged recurrence (the existing
rule) next to realised recurrence and flag sections whose tagged notes do not play the theme. Printed by
`studio analyze --all --json` as `theme_check`.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets; Linux and macOS CI build the same sources)

**Primary Dependencies**: mg_core only (the studio command only prints the block); no Qt, no network, no new library

**Storage**: N/A (computed on demand, nothing is saved)

**Testing**: CTest `core.theme_check` (known answers, incl. a compiled plan) and `cli.studio_analyze_reports`. Under the build-1000 rules the tests are written and compiled; their run is deferred to the final
test run.

**Target Platform**: Windows x64 (runs of record), Linux and macOS development builds

**Project Type**: desktop studio with a Qt-free core library and command-line tools

**Performance Goals**: linear in notes times theme length

**Constraints**: mg_core never links Qt; new floating-point maths uses the portable helpers; existing values, ids, order,
goldens and frozen records unchanged

**Scale/Scope**: one report block, one finding code

## Constitution Check

- Principle I (platforms): portable C++, no platform seam. PASS.
- Qt-free core: the computation lives in `src/analysis` (mg_core), guarded by the configure-time link check. PASS.
- Offline default: no provider, no network, nothing stored. PASS.
- Measurements are diagnostics, not quality: stated in the output. PASS.
- Historical evidence preserved: nothing recorded is recomputed or rewritten. PASS.

Post-design re-check: the design below adds no violation. PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1270-mg-1270-theme-check-verifies-that-tagged-notes-realise-the-theme/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/theme-check.md
├── checklists/
├── tasks.md, analysis.md
└── evidence/
```

### Source Code (repository root)

```text
include/midigenesis/analysis/theme_check.h   # report types, check, JSON
src/analysis/theme_check.cpp
src/cli/studio/studio_album_export.cpp       # analyze --all prints the block; output schema entry
tests/core_standalone/theme_check_check.cpp, tests/core/CMakeLists.txt
tests/cli/studio_analyze_reports.cmake, tests/cli/CMakeLists.txt   # shared with MG-1264 and MG-1233
```

**Structure Decision**: a separate analysis unit; `longform.theme_recurrence` is not touched.

## Algorithm

1. Per recorded motif with tagged notes; per section; per track: tagged notes (duration > 0), highest per onset, by
onset. 2. Degrees of the pitches in the song key (octave-aware, a chromatic note takes the degree below, semitones when
the scale is unknown) as the recorded motif stores them; a second reading in the key at the section start when it differs.
3. From left: the longest prefix of the theme that matches at i. Full length: statement, i += n. A prefix that reaches the
last note of the list with length >= max(2, min(3, n-1)): statement, stop. Otherwise i += 1. The reading with more realised
notes is kept. 4. Share, verdict at 0.5, finding, and the two recurrence figures for the main theme.

## Complexity Tracking

No constitution violations.
