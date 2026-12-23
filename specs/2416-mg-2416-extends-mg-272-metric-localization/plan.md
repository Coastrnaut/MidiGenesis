# Implementation Plan: MG-2416 Change localization (extends MG-272)

**Branch**: `feat/spec-ahead-10` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2416-mg-2416-extends-mg-272-metric-localization/spec.md`

## Summary

Add a read-only, Qt-free change report on top of MG-272 bar slices: changed bars and notes between two versions,
per-bar before/after/change for one metric, ranked passages, merged difference regions and the status of every
MG-272 flagged slice. Add an opt-in limit block to the MG-687 motif search report. The checks run through one
standalone core program with six cases. Studio display is a split.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang on Linux and macOS)

**Primary Dependencies**: mg_core only (analysis module); no new dependency

**Storage**: N/A (in-memory reports, JSON printed by the test tool)

**Testing**: CTest; one `mg_test_program(mg_core_tests ...)` standalone check with cases ac01..ac06

**Target Platform**: Windows x64 of record; Linux x64 and macOS arm64 development

**Project Type**: desktop app with a Qt-free core library

**Performance Goals**: one change report re-runs MG-272 bar localization twice; under 1 s on a 200-bar fixture

**Constraints**: Qt-free, offline, deterministic; no metric registry rows; song-level values and stored reports unchanged

**Scale/Scope**: about 2.5 h of implementation (one new source file, one header, one option, one test program)

## Constitution Check

- I Native toolchains: C++/CMake only. PASS
- II Offline deterministic core: Qt-free analysis, no network, deterministic order rules (Clarifications). PASS
- III Modular engines: new analysis function; no engine change. PASS
- IV MIDI correctness: inputs never modified (FR-006); planted fixtures. PASS
- V Proportionate verification: six targeted cases with planted faults. PASS
- VI Honest quality: no new metric, no quality claim, the CHART is not read or changed. PASS
- VII Provenance: no copied music; fixtures are synthetic. PASS

Post-design re-check: PASS (no change).

## Files (opened and checked)

| File | Change |
|------|--------|
| `include/midigenesis/analysis/localization.h` | read only: `MetricSlice`, `LocalizationOptions`, `localizeMetric` reused |
| `src/analysis/localization.cpp` | unchanged (MG-272 output stays byte-identical) |
| `include/midigenesis/analysis/change_localization.h` | new: `ChangeLocalization`, `localizeChange(before, after, metricId, options)` |
| `src/analysis/change_localization.cpp` | new (picked up by the analysis module glob in `src/CMakeLists.txt`, no CMake edit) |
| `include/midigenesis/analysis/motif_search.h` | add `MotifSearchLimits` and an opt-in `bool includeLimits` overload of `motifSearchReportJson`; existing signature and output unchanged |
| `src/analysis/motif_search.cpp` | compute skipped ranks per track (distinct simultaneous pitches beyond `kMaxVoiceRanks`) and emit the limit block only when asked |
| `tests/tools/metric_tool.cpp` | new `localize-change <before> <after> <id>` sub-command (additive; the existing `localize` is unchanged) |
| `tests/core_standalone/mg2416_change_localization_check.cpp` | new: cases ac01..ac06 on synthetic compositions built in code |
| `tests/core/CMakeLists.txt` | register `backlog.r8_143.ac01..ac06` with `mg_core_tests mg2416_change_localization_check acNN` |
| `tests/governance/gate_core_step/core-step-dropped-tests.tsv` | only if the gate's core filter drops the new tests (checked at implement) |

## Design

1. Note matching (research.md R1): stable note id first, then (track id, onset, pitch, duration). Changed notes per bar
   = added + removed + modified (identity kept, any of pitch, onset, duration, velocity changed). Bars come from each
   version's own `timeMap.tickToBar`; differing meter maps mark every bar from the first differing meter event.
2. Per-bar metric change: call `localizeMetric(before, id, {Bar})` and `localizeMetric(after, id, {Bar})`; pair slices
   by bar index; change = after - before when both known; else the bar is listed unknown with the reason.
3. Ranking: |change| descending, then bar ascending; ranked passage carries the after-version note ids of the bar.
4. Regions: bars with |change| >= threshold, merged when consecutive, as half-open [startBar, endBar) with the largest
   |change|.
5. Finding status: rerun `localizeMetric` with all kinds on both versions; pair flagged slices by (kind, index) and
   classify per the Clarifications rule.
6. Motif limits: in `searchMotifAllVoices` count per track the maximum distinct pitches at one onset; skipped ranks =
   max(0, distinct - 2 x kMaxVoiceRanks) in the merged top/bottom view; `limitReached` = any skipped > 0.
   Report fields under `limits` only when `includeLimits` is set.

## Planted faults (one per case)

- ac01: change report returns no changed bars (MG-272 passed state: single-version only) -> the case fails.
- ac02: limit block absent with `includeLimits` set -> fails.
- ac03: hit bar range shifted by one bar -> fails.
- ac04: ranking disabled (bars in index order) -> bar 5 is not first -> fails.
- ac05: regions not merged -> three entries instead of two -> fails.
- ac06: every finding reported "changed" -> the bar-2 stable check fails.

Each fault is a compile-time switch in the test program (`MG2416_PLANT=acNN`) that wraps the result, so the
production code carries no fault hooks.

## Project Structure

```text
specs/2416-mg-2416-extends-mg-272-metric-localization/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/change-report.md
└── tasks.md
```

## Splits

- Studio display (A/B audition panel, motif lane details, metric details, analysis screen, critique findings panel in
  src/gui) goes to the studio window slot as a separate id.

## Complexity Tracking

None.
