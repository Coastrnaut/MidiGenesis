# Implementation Plan: MG-276 Evaluation visualization

**Branch**: `worktree-agent-ace89066549200fa2` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Computation in mg_core, presentation in the studio. Core: `include/midigenesis/analysis/evaluation_view.h` and
Qt-free `src/analysis/evaluation_view.cpp`: `buildEvaluationView(c, metricIds)` (MG-266 self-similarity, MG-262
tension, energy proxy, per-track breakdown via `computeSymbolicMetrics` on track-only copies),
`candidateDifferences(a, b)`, JSON/CSV exports (`evaluationViewJson`, `evaluationViewCsv`, `differencesJson`,
`differencesCsv`, `differencesLongCsv`). Studio: `src/gui/evaluation.h/.cpp` with four `QAbstractTableModel`s
(similarity heatmap, curves, track breakdown, candidate differences), `EvaluationPlot` (QPainter heatmap + curves,
offscreen `render(QSize)`), and `EvaluationPanel` (tabs with `QTableView`s named and with named corner buttons,
Refresh / Export JSON / Export CSV buttons with accessible names, lazy recompute when visible, atomic `QSaveFile`
export). `MainWindow` adds a `dockEvaluation` dock tabified with the Quality dock and an `evaluation()` accessor;
the variation browser's compare action is unchanged.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets/Gui (studio only)

**Primary Dependencies**: mg_core (registry, form, tension, calibration symbolic vector); mg_gui

**Storage**: user-chosen export files only

**Testing**: QtTest `tests/gui/test_evaluation.cpp` (offscreen; models, rendered plot pixels, exports, dock and accessibility); existing `test_studio` (accessibility smoke now also covers the new dock)

**Target Platform**: Windows x64 native

**Project Type**: core library + Qt desktop studio

**Performance Goals**: view of an 8-bar fixture computed in < 1 s Debug; recompute only while visible

**Constraints**: mg_core stays Qt-free; no metric changes; offline; accessible names on all buttons (Qt 6.8 CI)

**Scale/Scope**: 1 core module, 1 studio module, 1 dock

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass: core view deterministic, no I/O; exports only on user request |
| III Modular engines | Pass: core computes, studio presents; Qt only in src/gui |
| IV MIDI correctness | Not affected (read-only) |
| V Test-first | Pass: red build to `.autonomy/evidence/MG-276/red-phase-build.log` |
| VI Honest quality | Pass: proxies labelled, unknowns shown as unknown, no quality score |
| VII Provenance | Pass: self-similarity after Foote 2000 (S028), tension proxy MG-262 (S010 tension ribbons for visualising tension), evaluation reporting S032; no new source |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/analysis/evaluation_view.h  # new (core)
src/analysis/evaluation_view.cpp                # new (core)
src/gui/evaluation.h, src/gui/evaluation.cpp    # new (studio)
src/gui/mainwindow.h, src/gui/mainwindow.cpp    # + dockEvaluation, evaluation() accessor
tests/gui/test_evaluation.cpp                   # new
docs/metrics/evaluation-view.md                 # new (layouts, proxies, limitations)
```

## Complexity Tracking

None.
