# Tasks: The Song factory Run page shows the pinned plan it asks the person to approve (MG-4720)

**Input**: Design documents from `specs/4720-mg-4720-factory-pilot-shows-pinned-plan/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/run-page-plan.md, quickstart.md

**Tests**: requested (spec FR-006, FR-007, FR-008). The planted tests are written first and must fail on the current code.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [ ] T001 Merge current main into the feature branch and confirm the line references of research.md in src/gui/factory_run_page.cpp (232-236, 299-311, 313-352, 362, 418-466), src/ai/factory/factory_run.cpp (442-493, 827-869, 1052, 1632), include/midigenesis/ai/factory.h (316-320, 388-414), src/cli/factory_batch_cli.cpp (44-60, 510-521, 571-573) and src/gui/studio_shell.cpp (1130-1165, 1527); record any drift in research.md
- [x] T002 Review and tick every item of checklists/requirements.md and checklists/consent.md against spec.md, plan.md and contracts/run-page-plan.md; fix the spec or plan for any item that fails (done in the outside spec review 2026-12-25: 0 open boxes; CLAUDE.md "Review checklists before implement")

## Phase 2: Foundational (the studio's resolver, needed by every page test)

- [ ] T003 Move `factoryPanelRoutes(QWidget*)` unchanged from the unnamed namespace of src/gui/studio_shell.cpp (1130-1165) into new src/gui/factory_panel_routes.h and src/gui/factory_panel_routes.cpp (namespace `mg::gui`), add both to the studio GUI library's source list in its CMakeLists, and include the header in src/gui/studio_shell.cpp where the page is wired (1527)
- [ ] T004 In tests/gui/test_factory_panel.cpp build every `FactoryRunPage` with `factoryPanelRoutes(&window)` (a plain QWidget with no `AiConnectionWiring`); replace `switchable` with a wrapper that calls the studio resolver and wraps the returned route in the existing `GuardedMock` when `gGuarded` is set; keep `mockOnly` only for the runner-level calls (around 620-625) with a comment that no page is built there
- [ ] T005 Update `runRouteUnavailableAndFlags` in tests/gui/test_factory_panel.cpp to the studio resolver's codes: a Claude Code arm with no connected Claude Code refused `factory.cli_missing`, an API arm refused `factory.route_unavailable`, no attempt folder written; run test_factory_panel: all existing slots pass

## Phase 3: User Story 1 - What I read is what I approve (P1) MVP

**Goal**: the plan pins pilot, jobs and cell cap; the page renders pilot rows, pilot count, purpose, USD-eq cap, jobs and cell cap from the pin and refuses box values that differ.
**Independent Test**: slots `runPagePilotIsThePinnedPilot` and `runPagePinsRunOptions`, and the runner/CLI pin test.

### Tests (write first; must fail on current code)

- [ ] T006 [US1] Add slot `runPagePilotIsThePinnedPilot` in tests/gui/test_factory_panel.cpp: plan `run` with pilot 1, jobs 2, no cell cap on page A; on page B (same folder) set Pilot to 2 and Plan -> false, `lastCode()` = `factory.pilot_pinned`, text names 1 and 2, `planSha()` empty, `approve()` refused, no `consent.json`; set Pilot to 1 and Plan -> one row with "pilot" in the pilot column, caps label contains "pilot 1", "2 at a time", "cell cap none" and "USD-eq cap none", `planSha()` equals the sha256 of `run.json`; approve and start -> cell 1 replied, cells 2-3 not sent (no attempt folders), `factory.pilot_hold` (FR-007)
- [ ] T007 [US1] Add a case with a pinned USD-eq cap (plan the folder through `fac::runFactory` with `RunOptions::caps` set, as `factory plan` does) and require the caps label to name that cap, in tests/gui/test_factory_panel.cpp
- [ ] T008 [US1] Add slot `runPagePinsRunOptions` in tests/gui/test_factory_panel.cpp: a new plan's `run.json` holds `"run_options": {"jobs": 2, "cap_cells": null}`; page B with Jobs 3 (and separately Cell cap 5) on that folder -> Plan refused `factory.run_options_changed` naming the pinned and given values, `planSha()` empty, no `consent.json`; an older folder whose `run.json` has no `run_options` (write it by removing the field from a planned folder and recomputing nothing else) -> Plan shows the sha256 of the unchanged `run.json`, the caps label says the jobs and cell cap "are not pinned in this older plan", and `run.json` is byte-identical afterwards (FR-001, FR-002a, SC-005)
- [ ] T009 [P] [US1] Add the runner and command-line pin cases in tests/cli/factory/test_factory_cli_route.cpp (or the runner's own factory check that covers the MG-3656 caps re-pin; find it by `caps_replanned`): `factory plan --jobs 2 --cap-cells 1` writes `run_options` `{jobs 2, cap_cells 1}`; `factory run --jobs 3` on that folder refused `factory.run_options_changed`, nothing sent and no attempt folder; `factory run` with no `--jobs`/`--cap-cells` runs with the pinned values (one send per start under cap 1); `factory rerun --cap-cells 2` refused the same way; an older `run.json` without `run_options` is never extended and keeps its sha; a `factory interleave` plan has no `run_options` (spec US2 scenario 4, FR-002a)
- [ ] T010 [US1] Build and run test_factory_panel and the T009 test; record in the converge notes that T006, T008 and T009 fail on the unfixed code (two pilot rows and "pilot 2"; no `run_options`; `--jobs 3` accepted)

### Implementation

- [ ] T011 [US1] In include/midigenesis/ai/factory.h add to `RunResult` (388-399) `pinnedPilot` (int, 0 = none), `pinnedPurpose` (string), `pinnedCaps` (Json, null when none) and `pinnedRunOptions` (Json `{jobs, cap_cells}`, null for an older plan); add to `RunOptions` (316-320) `pinRunOptions`, `jobsGiven`, `capCellsGiven` (bool); add the trailing `const Json& runOptions = Json()` parameter to `planRun` (410-414) and document `factory.run_options_changed` in its comment (research R6)
- [ ] T012 [US1] In src/ai/factory/factory_run.cpp `planRun` (391-493): for a new folder write `run_options` `{"jobs": <1..16>, "cap_cells": <int >= 1 or null>}` into the pin when `runOptions` is not null; for an existing pin with `run_options`, keep the pinned values for keys not given and refuse `factory.run_options_changed` (owner wording, contracts/run-page-plan.md) when a given value differs, before anything is written; never extend a pin without `run_options`
- [ ] T013 [US1] In src/ai/factory/factory_run.cpp `runFactory` (825-869, 1052, 1632): pass `{jobs, cap_cells}` with the given flags to `planRun` when `pinRunOptions` is set, then use the pinned jobs and cell cap when the pin has them; fill `pinnedPilot`, `pinnedPurpose`, `pinnedCaps` and `pinnedRunOptions` from `pin.value()` before the dry-run return and on the other returns
- [ ] T014 [US1] In src/cli/factory_batch_cli.cpp (510-521): set `pinRunOptions` for `plan`, `run` and `rerun`, `jobsGiven`/`capCellsGiven` only when `--jobs`/`--cap-cells` are named, accept both on `factory plan` (usage line 46-48 with the owner-wording "(pinned in the plan; run and rerun keep them)"), and pass the same run options to the `--detach` pre-check `planRun` (571-573); `factory interleave` and `factory ask` (src/ai/factory/factory_interleave.cpp:241, src/orchestration/factory_ask_plan.cpp:42) stay unchanged
- [ ] T015 [US1] In `FactoryRunPage::options()` and `plan()` (src/gui/factory_run_page.cpp 299-352): set `pinRunOptions` and both given flags from the boxes; refuse `factory.pilot_pinned` (owner wording) when `pinnedPilot != pilot_->value()` and show the runner's `factory.run_options_changed` refusal, leaving no plan shown in both cases; otherwise fill the pilot column from `pinnedPilot` (332) and the caps line from the pin (337-341) with purpose, USD-eq cap ("none" when null), pinned jobs and cell cap, or the boxes' values with the "not pinned in this older plan" words when `pinnedRunOptions` is null
- [ ] T016 [US1] Run test_factory_panel and the T009 test: T006-T009 pass; name in the converge notes any test or fixture whose fixed plan sha changed because new plans now hold `run_options` (golden change, plan.md)

## Phase 4: User Story 2 - Changing a box after the plan withdraws it (P1)

**Goal**: box changes withdraw the plan; Start and rerun need a matching shown plan.
**Independent Test**: new checks in `runPlanApproveStartRerun` and `approvalNamesRestartAndCoversReruns`.

### Tests (write first)

- [ ] T017 [US2] In tests/gui/test_factory_panel.cpp `runPlanApproveStartRerun`: plan a new folder with Jobs 2, then change Jobs to 3: `planSha()` empty, `approve()` and `start()` refuse `consent.required`, no attempt folder; Plan again: refused `factory.run_options_changed`; Jobs back to 2 and Plan: the same plan sha is shown again; in another new folder plan with Jobs 3: caps label shows "3 at a time". Repeat the withdrawal for Pilot (then refused per FR-002) and Cell cap (SC-003: each of the three boxes)
- [ ] T018 [US2] Add a check that a page which never pressed Plan refuses Start and rerun with `consent.required` even when the folder holds a valid `consent.json`, and that `consent.json` is byte-identical afterwards; then Plan (same sha shown) and Start without a new approval runs (spec edge case: reopen after approval), in tests/gui/test_factory_panel.cpp; adjust `runPageTypedFiguresHonourTheStoredHold` (around 814-880) so it plans before starting if it does not already

### Implementation

- [ ] T019 [US2] Record the shown plan (plan sha, pilot, jobs, cell cap, run folder, whether the run options are pinned) in src/gui/factory_run_page.h/.cpp after a successful Plan; connect `valueChanged` of `pilot_`, `jobs_`, `cap_` to clear it with the table and request view (as at 232-236) and set the owner-wording state line
- [ ] T020 [US2] In `FactoryRunPage::launch()` (src/gui/factory_run_page.cpp 432) refuse `consent.required` with the owner-wording text before any route is resolved when no plan is shown or `options()` differs from the shown values
- [ ] T021 [US2] Run test_factory_panel: all slots pass

## Phase 5: User Story 3 - The tests use the studio's own resolver (P2)

**Goal**: the approval tests prove what the studio does; every new refusal stops before any route (FR-008).
**Independent Test**: slots with the studio resolver; `runPageRefusalsReachNoRoute`.

- [ ] T022 [US3] Add an approval-gate case through the studio resolver with a Claude Code arm after approval: Start refused `factory.cli_missing`, no attempt folder, no other route tried, in tests/gui/test_factory_panel.cpp
- [ ] T023 [US3] Add slot `runPageRefusalsReachNoRoute` in tests/gui/test_factory_panel.cpp (FR-008, SC-006, research R7): wrap the studio resolver with a call counter; for `factory.pilot_pinned`, `factory.run_options_changed`, `consent.required` after a box change and `consent.required` with no shown plan, require 0 resolver calls, no attempt folder and `consent.json` byte-identical; after a valid approval change one cell's `request.txt` and require `factory.request_changed` with nothing sent; with `gGuarded` set require the guard's refusal before any send and no fallback route tried
- [ ] T024 [US3] Search tests/gui for other `FactoryRunPage(` constructions with stub resolvers and move them to `factoryPanelRoutes` (or state in a comment why a runner-level stub is kept); run test_factory_panel: T022 and T023 pass

## Phase 6: Polish and cross-cutting

- [ ] T025 Targeted tests (cycle-time rule 2) after the final `git merge main`, through the test token: `ctest --preset agent-ninja-release -R "^test_factory_panel$" -j 8`, the studio suite (src/gui changed), the factory runner and CLI tests touched by T009-T014 (`ctest -R "factory"`), the CLI suite (src/cli changed), and `ctest --preset agent-ninja-product` because tests/ and CMake files changed
- [ ] T026 [P] Regenerate generated lists if the CLI usage catalog (tests/resources/generated/reference/cli/), the GUI text catalog or source lists are generated, in a separate last commit
- [ ] T027 Write converge notes: what ran, that T006, T008 and T009 failed before the fix, the named plan-sha golden changes, and the open owner items (OD-4720-1 reversible default: jobs and cell cap pinned in new plans; owner wording of the new texts)

## Dependencies

- T001 first; Phase 2 (T003-T005) before every story (all page tests use the studio resolver).
- T011 before T012-T015; T012-T013 before T014-T015.
- US1 before US2 (both edit factory_run_page.cpp and the same test file). US3 after US1 and US2 (T023 exercises their refusals); T022 may run beside US1.

## Parallel examples

- T009 (CLI/runner test file) beside T006-T008 (page test file).
- T014 (CLI) beside T015 (page) once T011-T013 are done.
- T022 beside Phase 3.

## Implementation strategy

MVP is Phase 2 plus US1 (the approved plan pins and shows the pilot, jobs and cell cap). US2 binds the shown plan on the
page (and protects older plans); US3 completes the resolver coverage and the FR-008 proof. Commit after each phase.
