# Implementation Plan: Bar-copy and looping findings for leads

**Branch**: `feat/b1000-metrics-2` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1264-mg-1264-bar-copy-and-looping-findings-for-leads/spec.md`

## Summary

A read-only report of exact bar repetition per lead: bar-copy share, longest exact repeat in bars, longest run of bar
copies and an advisory `melody.looping` finding from three copies on. Printed by `studio analyze --all --json` as
`lead_repetition`.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets; Linux and macOS CI build the same sources)

**Primary Dependencies**: mg_core only (the studio command only prints the block); no Qt, no network, no new library

**Storage**: N/A (computed on demand, nothing is saved)

**Testing**: CTest `core.lead_repetition` (known answers) and `cli.studio_analyze_reports` (the block in the real command). Under the build-1000 rules the tests are written and compiled; their run is deferred to the final
test run.

**Target Platform**: Windows x64 (runs of record), Linux and macOS development builds

**Project Type**: desktop studio with a Qt-free core library and command-line tools

**Performance Goals**: quadratic in bars for the longest repeat (bars are compared as integer codes; one row of memory), linear otherwise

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
specs/1264-mg-1264-bar-copy-and-looping-findings-for-leads/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/lead-repetition.md
├── checklists/
├── tasks.md, analysis.md
└── evidence/
```

### Source Code (repository root)

```text
include/midigenesis/analysis/lead_repetition.h   # report types, measurement, JSON
src/analysis/lead_repetition.cpp
src/cli/studio/studio_album_export.cpp           # analyze --all prints the block; output schema entry
tests/core_standalone/lead_repetition_check.cpp, tests/core/CMakeLists.txt
tests/cli/studio_analyze_reports.cmake, tests/cli/CMakeLists.txt   # shared with MG-1270 and MG-1233
```

**Structure Decision**: one small analysis unit; the studio command holds no logic.

## Algorithm

1. Leads: Lead-role non-drum tracks with a note of positive duration, else the notes of the shared melody line. 2. Bar
content: sorted unique (start in bar, duration, pitch), with the bar length; equal contents share one integer code, silent
bars have code 0 per bar length. 3. Copies: bar b with content and code(b) = code(b-1). 4. Longest repeat: longest common
run of bars at places i < j with L <= j - i whose first and last bar have content (run lengths by dynamic programming,
then trimmed at silent ends). 5. Finding when the longest run of copies is at least 3, located from the bar before the run
to its end.

## Complexity Tracking

No constitution violations.
