---
description: "Task list for MG-2563 Extends MG-545 Interaction latency"
---

# Tasks: MG-2563 Extends MG-545 Interaction latency

**Input**: specs/2563-mg-2563-extends-mg-545-interaction-latency/ (spec.md, plan.md, research.md, data-model.md, contracts/latency-report-v3.md)
**Tests**: required; checker fixtures first.

**Feature CTest regex**: `^(perf\.interaction_latency_smoke|perf\.interaction_latency_checker|backlog\.r8_290\.ac0[12])$`

**Planted faults** (each must make its test fail):
- PF-1 (`backlog.r8_290.ac01`, US1/US2): MG-545 behaviour reverted: v3 report written without the zoom row (fixture `interaction_latency_v3_missing_zoom.json`).
- PF-2 (`backlog.r8_290.ac01`, US2): commit row interval extended to the store's return, or a `met` verdict on `durable_flush` (fixtures `_v3_merged_commit.json`, `_v3_verdict_on_durable.json`).
- PF-3 (`backlog.r8_290.ac02`, US3): a measured backend without undock/redock rows (fixture `_v3_backend_missing.json`).
- PF-4 (`backlog.r8_290.ac02`, US3): a one-path hit offset making a probe mismatch (fixture `_v3_parity_mismatch.json`; in the bench, an `--plant-parity-offset` test-only flag that shifts probes on one path must make the smoke fail).

**Split**: Phases 2-4 = **MG-2563a** (zoom row, feedback/durable kinds, schema v3); Phase 5 = **MG-2563b** (backends, undock/redock, parity; needs 2563a).

## Phase 1: Setup

- [ ] T001 Read the v2 writer (`report["schema"]` at tests/tools/interaction_latency_bench.cpp:356) and the checker's v1/v2 branches (tools/repo_check/checks/interaction_latency.cpp:22-40) and note the row fields to keep; no code change

## Phase 2: Foundational (2563a)

- [ ] T002 [P] Write fixtures first: tests/fixtures/perf/interaction_latency_v3_valid.json, _v3_missing_zoom.json, _v3_verdict_on_durable.json, _v3_merged_commit.json, _v3_backend_missing.json, _v3_parity_mismatch.json (data-model.md: `kind` "feedback | durable | core"; `met` on feedback rows only; `backends[]` with `measured` and `reason`; `parity` with `probes`, `matches`, `first_mismatch`)
- [ ] T003 Add schema `mg.interaction.latency.v3` to tools/repo_check/checks/interaction_latency.cpp: keep the v1 and v2 rules unchanged; v3 requires `kind` on every row, refuses `met` on durable/core rows, requires a zoom row per case and commit (feedback) plus durable_flush (durable) per case; register the six fixtures in the self-test table and raise the PASS count in tests/repo_check/batches/r6-276.cmake from `cases=18` to `cases=24`

## Phase 3: User Story 1 - Zoom row (P1, 2563a)

**Independent test**: `perf.interaction_latency_smoke` report has zoom rows; PF-1 fixture refused.

- [ ] T004 [US1] Add the `zoom` interaction to tests/tools/interaction_latency_bench.cpp: real Ctrl+wheel QWheelEvent (angle delta +120 / -120 alternating) at the roll centre via QCoreApplication::sendEvent, sample ends at the roll's paintEvent (render into image, paint counter +1), effect = viewport zoom changed; a sample at the zoom limit counts in `no_effect` and is excluded from percentiles; same cases and count as click_select; a sample over 60 s stops the row with reason "sample over 60 s"
- [ ] T005 [US1] Register `backlog.r8_290.ac01` in tests/performance.cmake running the smoke driver and the checker on the v3 report plus the PF-1/PF-2 fixtures (refusal expected), RUN_SERIAL, offscreen environment as `perf.interaction_latency_smoke`

## Phase 4: User Story 2 - Feedback apart from durable (P1, 2563a)

**Independent test**: PF-2 fixtures refused; smoke report rows carry `kind`.

- [ ] T006 [US2] Write `kind` on every row in tests/tools/interaction_latency_bench.cpp (feedback: click_select, drag_preview, commit, zoom, undock, redock, store_ui_block; durable: durable_flush; core: hit_test_core), `met` only on feedback rows; bump the written schema to v3
- [ ] T007 [US2] Update tests/perf/interaction_latency_smoke.cmake to expect the v3 schema (checker `--smoke`)

## Phase 5: User Story 3 - Backends and parity (P2, 2563b)

**Independent test**: `backlog.r8_290.ac02`; PF-3/PF-4 refused.

- [ ] T008 [US3] In tests/tools/interaction_latency_bench.cpp build `backends[]` from `decideBackend()` (include/midigenesis/pianoroll/backend_select.h) for software and accelerated; an unavailable path is `measured: false` with `BackendDecision.reason`, never a number
- [ ] T009 [US3] Add `undock` / `redock` rows per measured backend: build the studio2 MainWindow offscreen (options as in tests/gui/test_menu_letters_free.cpp), trigger `actionOpenEditorWindow` (src/gui/studio_shell.cpp:1718) and time until the AuxWindow roll's first paint; close the AuxWindow and time until the docked roll's next paint; effects: AuxWindow visible / gone; a sample over 60 s stops the row with reason "sample over 60 s"
- [ ] T010 [US3] Add the `parity` block: probes = visible note centres (at most 500) plus a fixed 20 x 10 grid; deliver press/release on each measured backend's roll and compare selections (note id or none) with the core `roll::hitTest` of the same scene and viewport (include/midigenesis/pianoroll/hittest.h) and between backends when two are measured; with one backend the pair is `not compared` with the reason; add the test-only `--plant-parity-offset` flag (PF-4)
- [ ] T011 [US3] Extend the checker v3 rules in tools/repo_check/checks/interaction_latency.cpp: both software and accelerated appear in `backends[]`; each measured backend has undock and redock rows; unmeasured backends have a reason and no rows; `parity.matches == parity.probes` when compared
- [ ] T012 [US3] Register `backlog.r8_290.ac02` in tests/performance.cmake: smoke with backends and parity, then the bench with `--plant-parity-offset` must exit 1 or its report be refused, plus PF-3/PF-4 fixtures refused; RUN_SERIAL, offscreen

## Phase 6: Polish

- [ ] T013 Add rows for new tests dropped by the gate core filter to tests/governance/gate_core_step/core-step-dropped-tests.tsv (sorted) and honesty entries for the new test drivers to tests/r6/end_user_paths/honesty-reasons.json
- [ ] T014 Run the feature CTest regex through the test token; record the results in quickstart.md

## Dependencies

- Phase 2 before US1-US3. US1 and US2 share the bench file (sequential). US3 (2563b) needs 2563a.

## Parallel examples

- T002 fixtures in parallel with T001 reading.

## Implementation strategy

MVP = Phases 1-4 (2563a). Then Phase 5 (2563b).

## Phase 7: Convergence

- [ ] T015 Write the zoom interaction with no_effect counting and the `kind` field, and bump the bench report to `mg.interaction.latency.v3` in tests/tools/interaction_latency_bench.cpp per FR-001, FR-002, FR-003, FR-007, SC-001 (missing)
- [ ] T016 Add backends[], undock/redock rows through the studio's actionOpenEditorWindow and the parity block with --plant-parity-offset to the bench per FR-005, FR-006, SC-003, SC-004 (missing)
- [ ] T017 Register backlog.r8_290.ac01 and backlog.r8_290.ac02 (tier_gate, RUN_SERIAL, offscreen) running the v3 smoke and the planted faults per SC-005 (missing)
