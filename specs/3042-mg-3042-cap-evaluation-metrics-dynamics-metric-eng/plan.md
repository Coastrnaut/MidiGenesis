# Implementation Plan: MG-3042 Dynamics shown per part, from velocity and controllers

**Branch**: `feat/spec-ahead-5` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A new Qt-free core report `dynamicsReport(c)` (schema `mg.dynamics_report/1`) built like the MG-3056 playing report: per part, the swell carrier (velocity / controller / both / none) from per-bar velocity means and per-bar CC7/CC11 values, accent steps within the part, mean velocity; per role, within-role and cross-role levels. `midigenesis analyze` adds it as `dynamics` outside `--all`, next to `playing` (src/cli/main.cpp:1046-1047). The registry metrics `expressive.dynamic_range` and `expressive.accent_consistency` (src/analysis/metric_expressive.cpp:58-61, 74-77, 120-231) are not touched.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core score model (`Track::notes`, `Track::controls`, `ControlEvent{tick,type,a,b}`, `TrackRole`, `roleName`), `TimeMap::tickToBar` (include/midigenesis/core/time.h)
**Storage**: none
**Testing**: core program `tests/analysis/dynamics_report_check.cpp`; CLI script `tests/cli/analyze_dynamics.cmake`; analyze-output consumer tests (cli.r6_seam_metrics_in_analyze, cli.open_notes, mgl.genre.kept_and_checked, cli.analyze_all_metrics)
**Target Platform**: Windows x64 of record; Linux and macOS development
**Project Type**: Qt-free core plus CLI
**Performance Goals**: one pass over notes and controls per part
**Constraints**: `--all` output byte-identical; no registry row; no reader in the CHART, ranges, scores or gates
**Scale/Scope**: 1 header, 1 source, 2 main.cpp lines, 2 tests

## Constitution Check

- I toolchains: C++20, CMake. PASS
- II offline, deterministic: pure reading, score order. PASS
- III Qt-free core: report in mg_core. PASS
- IV MIDI correctness: bars from the time map (meter changes respected); controller values read from the part's own events. PASS
- V proportionate verification: planted songs for each story and 3 planted wrong reports. PASS
- VI honest claims: report only; no claim about loudness heard. PASS
- VII provenance: made-up fixtures. PASS

Post-design: PASS.

## Project Structure

### Documentation

```text
specs/3042-mg-3042-cap-evaluation-metrics-dynamics-metric-eng/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/dynamics-report.md
└── tasks.md
```

### Source Code

```text
include/midigenesis/analysis/dynamics_report.h  NEW  DynamicsPart, RoleLevels, DynamicsReport; dynamicsReport(c); dynamicsReportToJson(r)
src/analysis/dynamics_report.cpp                NEW  (globbed, src/CMakeLists.txt:19-22; re-run cmake --preset)
src/cli/main.cpp                                EDIT include; after line 1047: if (!all && !report.empty()) out["dynamics"] = ...
tests/analysis/dynamics_report_check.cpp        NEW  cases swell, accents, levels, planted
tests/analysis/CMakeLists.txt                   EDIT register 4 cases (pattern lines 3-10)
tests/cli/analyze_dynamics.cmake                NEW  dynamics present without --all, absent with --all
tests/cli/CMakeLists.txt                        EDIT register cli.analyze_dynamics
tests/r6/end_user_paths/honesty-reasons.json    EDIT reviewed entry
```

Code read for this plan:
- `include/midigenesis/analysis/playing_report.h:1-50`, `src/analysis/playing_report.cpp:158-180`: report struct, `empty()`, `...ToJson` with an `about` text.
- `include/midigenesis/core/score.h:33-46,63-64`: `ControlType::ControlChange`, `ControlEvent{tick, type, a (controller), b (value)}`, `Track::controls`, `TrackRole` order.
- `include/midigenesis/core/time.h`: `tickToBar` (0-based bar, meter changes anchored to bars).
- `src/analysis/metric_expressive.cpp:58-61,74-77`: the two song-wide metrics; unchanged.
- `src/cli/main.cpp:1046-1047`: `playing` added only when `!all`.

**Structure Decision**: separate report next to `playing`; no registry or metric change.

## Complexity Tracking

None.
