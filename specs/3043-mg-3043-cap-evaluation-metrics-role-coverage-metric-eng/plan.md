# Implementation Plan: MG-3043 A stray note is not counted as a part that plays

**Branch**: `feat/spec-ahead-5` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A new Qt-free core report `coverageReport(c)` (schema `mg.coverage_report/1`): per part the bars it sounds in, the song's bar count (`Composition::totalBars()`), and playing / stray / silent; the count of playing parts and `full`; per role the state of its best part. `midigenesis analyze` adds it as `coverage` outside `--all`, next to `playing` (src/cli/main.cpp:1046-1047). `arrangement.instrumentation_coverage` (src/analysis/analysis.cpp:486-488, src/analysis/metric_registry.cpp:164) is not touched.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core score model (`Note{start, duration}`, `Track{name, role, notes}`, `TrackRole`, `roleName`), `Composition::totalBars()` (src/core/score.cpp:35-45), `TimeMap::tickToBar`, `TimeMap::barToTick` (include/midigenesis/core/time.h:76-90)
**Storage**: none
**Testing**: core program `tests/analysis/coverage_report_check.cpp`; CLI script `tests/cli/analyze_coverage.cmake`; analyze-output consumer tests
**Target Platform**: Windows x64 of record; Linux and macOS development
**Project Type**: Qt-free core plus CLI
**Performance Goals**: one pass over notes; bars per note bounded by the song's bar count
**Constraints**: `--all` byte-identical; no registry row; no reader in the CHART, ranges, scores or gates
**Scale/Scope**: 1 header, 1 source, 2 main.cpp lines, 2 tests

## Constitution Check

- I toolchains: C++20, CMake. PASS
- II offline, deterministic: pure reading. PASS
- III Qt-free core: report in mg_core. PASS
- IV MIDI correctness: bars from the time map; a note overlaps bar b when start < barToTick(b+1) and start + duration > barToTick(b). PASS
- V proportionate verification: four planted cases and one planted wrong report. PASS
- VI honest claims: report says it is not the song-wide metric. PASS
- VII provenance: made-up fixtures. PASS

Post-design: PASS.

## Project Structure

### Documentation

```text
specs/3043-mg-3043-cap-evaluation-metrics-role-coverage-metric-eng/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/coverage-report.md
└── tasks.md
```

### Source Code

```text
include/midigenesis/analysis/coverage_report.h  NEW  PartCoverage, RoleCoverage, CoverageReport; coverageReport(c); coverageReportToJson(r)
src/analysis/coverage_report.cpp                NEW  (globbed, src/CMakeLists.txt:19-22; re-run cmake --preset)
src/cli/main.cpp                                EDIT include; after line 1047: if (!all && !report.empty()) out["coverage"] = ...
tests/analysis/coverage_report_check.cpp        NEW  cases states, planted
tests/analysis/CMakeLists.txt                   EDIT register (pattern lines 3-10)
tests/cli/analyze_coverage.cmake                NEW  coverage present without --all, absent with --all
tests/cli/CMakeLists.txt                        EDIT register cli.analyze_coverage
tests/r6/end_user_paths/honesty-reasons.json    EDIT reviewed entry
```

Code read for this plan:
- `src/core/score.cpp:35-45`: `totalBars()` = max section end, else the bar of `endTick()` (rounded up).
- `src/analysis/analysis.cpp:486-488`, `src/analysis/metric_registry.cpp:164`: the song-wide coverage, tracks with notes / tracks; unchanged.
- `include/midigenesis/core/score.h:19-27,43-46`: `Note{start, duration}`, `TrackRole`.
- `include/midigenesis/analysis/playing_report.h`, `src/cli/main.cpp:1046-1047`: report struct with `empty()`, added only when `!all`.

**Structure Decision**: separate report; no registry or metric change.

## Complexity Tracking

None.
