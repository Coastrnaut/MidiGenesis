# Implementation Plan: MG-2563 Extends MG-545 Interaction latency

**Branch**: `feat/spec-ahead-6` (spec-ahead) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Extend the MG-545 evidence tool `tests/tools/interaction_latency_bench.cpp` and its checker
`tools/repo_check/checks/interaction_latency.cpp` (mg_repo_check `interaction-latency`) with report schema
`mg.interaction.latency.v3`: a `zoom` feedback row (real Ctrl+wheel QWheelEvent to the roll, timed to the drawn frame,
effect = viewport zoom changed), an explicit `kind` per row (feedback | durable | core) with the 100 ms verdict allowed
only on feedback rows, per-backend `undock` / `redock` rows (View > Undocked views > Editor window,
`actionOpenEditorWindow` in src/gui/studio_shell.cpp, opening an `AuxWindow`; closing it returns the editor) and a
`parity` block comparing hits of the same probe points on each available render path (`decideBackend` in
include/midigenesis/pianoroll/backend_select.h; `RollGlSurface` in src/gui/pianoroll_accel.h). Unavailable backends
are listed `measured: false` with the `BackendDecision.reason`. No product code changes.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets (bench only, in mg_studio_tests); mg_repo_check (C++, no Qt)
**Primary Dependencies**: mg_gui (LayeredRollWidget, LayeredRollEditor, StudioDocument, MainWindow/StudioShell for the undock command), mg_core pianoroll (backend_select, hittest)
**Storage**: report JSON in the build folder (smoke) or `--out FILE` (evidence run); temporary workspace
**Testing**: CTest `perf.interaction_latency_smoke` (RUN_SERIAL, offscreen), the checker's self-test fixtures in tests/fixtures/perf/
**Target Platform**: Windows record host for evidence; smoke on all three CI platforms offscreen
**Constraints**: real events through QCoreApplication::sendEvent; effect check per sample; host-only results; never judges speed in CTest
**Scale/Scope**: the MG-543 stress cases already used (song160 for smoke; notes100k, notes1m in evidence runs)

## Constitution Check

- I Native toolchains: C++/CMake only. PASS
- II Offline deterministic core: bench is offline on a temp workspace; mg_core untouched. PASS
- V Proportionate, honest verification: real input path, effect-checked samples, CTest checks structure not speed, "not measured" instead of invented numbers. PASS
- VI Honest quality: host-only figures, no reference-host claim; no metric registry rows. PASS
Post-design: PASS.

## Project Structure

```text
specs/2563-mg-2563-extends-mg-545-interaction-latency/ plan.md research.md data-model.md quickstart.md contracts/latency-report-v3.md tasks.md
tests/tools/interaction_latency_bench.cpp      # zoom row, kind field, undock/redock per backend, parity block, schema v3
tools/repo_check/checks/interaction_latency.cpp # accepts v1, v2, v3; v3 rules (kind, verdict only on feedback, zoom, backends, parity)
tests/fixtures/perf/interaction_latency_v3_*.json # valid + planted-invalid fixtures for the checker self-test
tests/perf/interaction_latency_smoke.cmake     # smoke pass writes v3 and runs the checker
tests/performance.cmake                        # backlog.r8_290.ac01 / ac02 registrations
tests/repo_check/batches/r6-276.cmake          # perf.interaction_latency_checker selftest case count 18 -> 24
```

**Structure Decision**: all changes in the evidence tool and its checker; product code unchanged (MG-545 FR-007 kept).
The undock path drives the real MainWindow in studio2 shell (as tests/gui/test_menu_letters_free.cpp builds it) because
the Editor window command lives on the shell.

## Complexity Tracking

None.

## Estimate

About 3 h; split proposal in spec Notes (2563a zoom + kind separation; 2563b backends + parity) if it runs over.
