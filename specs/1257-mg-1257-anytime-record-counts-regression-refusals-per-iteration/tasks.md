# Tasks: Anytime record counts regression refusals per iteration (MG-1257)

**Input**: Design documents from `specs/1257-mg-1257-anytime-record-counts-regression-refusals-per-iteration/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/curve-point.md

**Tests**: requested (AC names the curve; planted regressing-repair run and key-removed planted failure).

## Phase 1: Setup

- [ ] T001 Register `core.r8_auto_regressions_refused` (tests/r6/autonomy/stop/regressions_refused_check.cpp, pass `r8_auto_regressions_refused_check: OK`) in tests/core/CMakeLists.txt and `cli.r8_auto_regressions_refused` (cmake -P tests/r6/autonomy/cli/auto_regressions_refused.cmake, pass `r8_auto_regressions_refused: OK`) in tests/cli/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Add `int regressionsRefused = 0;` to `AnytimeRecord` in include/midigenesis/orchestration/autonomy_loop.h ("int >= 0") and the key `regressions_refused` to `AnytimeRecord::toJson` in src/orchestration/autonomy/autonomy_loop.cpp

## Phase 3: User Story 1 - The curve shows how many repairs were refused for regressing (P1)

**Goal**: every record and curve point carries the per-iteration count.
**Independent test**: `core.r8_auto_regressions_refused`, `cli.r8_auto_regressions_refused`.

- [ ] T003 [US1] In the record lambda of `AutonomyLoop::run` (src/orchestration/autonomy/autonomy_loop.cpp) count `run.steps` with `iteration == iteration`, `kind == "recheck"` and `code == kRecheckBrokenCode` into `a.regressionsRefused` (iteration 0 -> 0)
- [ ] T004 [US1] Add `regressions_refused` to each point of `curveJson` in src/cli/studio/studio_auto.cpp
- [ ] T005 [US1] tests/r6/autonomy/stop/regressions_refused_check.cpp: run breaking_repair.json and regressing_repair.json through the mock (World from auto_loop_common.h); for every record assert `regressionsRefused` equals the recheck steps of its iteration with code `orch.recheck.broken`, iteration 0 is 0, at least one record of the breaking run is 1, every record of the regressing run is 0, and the JSON has the key; planted failure: a copy of the record JSON with the key removed fails the "count present and equal" predicate
- [ ] T006 [US1] tests/r6/autonomy/cli/auto_regressions_refused.cmake: `studio auto run --provider mock --mock-script breaking_repair.json`, then `studio auto curve --run 1 --json`: every point has integer `regressions_refused`, at least one point shows 1, point 0 shows 0

## Phase 4: Polish

- [ ] T007 Build Release (build token) and run `core.r8_auto_regressions_refused`, `cli.r8_auto_regressions_refused`, `core.r6_auto_anytime_curve`, `core.r6_auto_stop_rules`, `cli.r6_auto_*`; record in specs/1257-mg-1257-anytime-record-counts-regression-refusals-per-iteration/evidence.md

## Dependencies

T001; T002 -> T003 -> T005; T004 -> T006; T007 last.

## Parallel opportunities

T004/T006 (CLI) beside T003/T005 (core).

## Implementation strategy

Single story; MVP = T002..T005, then the CLI surface.
