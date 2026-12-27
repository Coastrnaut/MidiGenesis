# Implementation Plan: Melody metrics in plan auditions, re-fitted motifs and a restricted screen (MG-2304)

**Branch**: `feat/spec-ahead-5` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Three opt-in additions over existing code, no metric or registry change:
1. `studio plan diff --melody-metrics` (src/cli/studio/studio_plan.cpp `cmdPlanDiff`, line 316) adds a `melody_metrics`
   block: `analysis::computeSymbolicMetrics` (include/midigenesis/analysis/calibration.h:105) on the head score and on
   `p->proposed.score` from `preview(...)` (line 272), rows for every value whose `findMetricSpec(id)->category` is
   `MetricCategory::Melody` (metric_registry.h:89), in registry order.
2. A core test that compiles two plans (motif over | C | F | G | C | and the same a fourth higher with `FOLLOW HARMONY
   ... TRANSPOSE`, MG-620) and compares `melody.motif_recurrence` from `computeSymbolicMetrics` on the melody track's
   notes, the source the analyze command uses with `--melody-track` (src/cli/main.cpp `cmdAnalyze`, line 927).
3. A candidate restriction in the screen: `ScreenOptions` (include/midigenesis/analysis/originality_screen.h:62) gains
   `std::vector<std::string> tracks` and `std::vector<SimRepr> features`; `originalityScreenJson` filters a copy of the
   candidate to the named tracks before any mode runs, and in `AllVoice` uses `features` instead of the fixed
   `{Interval, Contour}` list (src/analysis/originality_screen.cpp:507); `restricted_to` is written only when set.
   `studio screen` (src/cli/studio/studio_screen.cpp `cmdScreen`, line 121) reads `--tracks` and `--features`; the bundle
   export (include/midigenesis/export/package.h:188, src/export/package.cpp:1520) gets `screenTracks`/`screenFeatures`
   copied into `screenOptions`.

## Technical Context

**Language/Version**: C++20 (MSVC), CMake presets | **Dependencies**: none new | **Storage**: none (reports only)
**Testing**: CTest; core standalone test + CLI script tests | **Platform**: Windows x64 (Linux/macOS dev)
**Performance**: one extra metric pass per side in plan diff (as the existing analyze), negligible
**Constraints**: mg_core Qt-free; outputs byte-identical without the new options; offline; no provider

## Constitution Check

- Qt-free core: the screen change is in src/analysis (mg_core), no Qt. PASS.
- Offline, no provider, no spend: PASS. No silent fallback: refusals are typed errors. PASS.
- Stored projects and songs replay unchanged; metric values unchanged; no registry row (decision 325). PASS.
- CHART reads registry metric values only; nothing here changes a value or the set of values. No ruling needed, except
  FR-002's conditional: if the transposed motif's recurrence differs, changing the metric **needs a research ruling**
  and is not planned.

## Project Structure

```text
src/cli/studio/studio_plan.cpp          # --melody-metrics, diff params/output schema
src/analysis/originality_screen.cpp      # restriction
include/midigenesis/analysis/originality_screen.h
src/cli/studio/studio_screen.cpp         # --tracks, --features, catalog schema
include/midigenesis/export/package.h, src/export/package.cpp
tests/core_standalone/mg2304_motif_transpose_check.cpp  (new, backlog.r8_031.ac02)
tests/cli/studio/mg2304/mg2304_plan_diff.cmake, mg2304_screen.cmake (new, backlog.r8_031.ac01/ac03)
tests/fixtures/mg2304/ (plans, references)
docs/cli/README.md
```

## Complexity Tracking

None. Proposed split (about 4 h in total): MG-2304a US1 + US2 (about 2 h, studio_plan and a core test), MG-2304b US3
(about 2 h, screen engine, studio screen, bundle).
