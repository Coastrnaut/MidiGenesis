# Tasks: The Song factory Run page shows the pinned plan it asks the person to approve (MG-4720)

**Input**: Design documents from `specs/4720-mg-4720-factory-pilot-shows-pinned-plan/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/run-page-plan.md, quickstart.md

**Tests**: requested (spec FR-006, FR-007). The planted pilot test is written first and must fail on the current code.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [ ] T001 Merge current main into the feature branch and confirm the line references of research.md in src/gui/factory_run_page.cpp (232-236, 299-311, 313-352, 362, 418-466), src/ai/factory/factory_run.cpp (442-486, 858-869) and src/gui/studio_shell.cpp (1130-1165, 1527); record any drift in research.md
- [ ] T002 Review and tick every item of checklists/requirements.md and checklists/consent.md against spec.md, plan.md and contracts/run-page-plan.md; fix the spec or plan for any item that fails (CLAUDE.md "Review checklists before implement")

## Phase 2: Foundational (the studio's resolver, needed by every page test)

- [ ] T003 Move `factoryPanelRoutes(QWidget*)` unchanged from the unnamed namespace of src/gui/studio_shell.cpp (1130-1165) into new src/gui/factory_panel_routes.h and src/gui/factory_panel_routes.cpp (namespace `mg::gui`), add both to the studio GUI library's source list in its CMakeLists, and include the header in src/gui/studio_shell.cpp where the page is wired (1527)
- [ ] T004 In tests/gui/test_factory_panel.cpp build every `FactoryRunPage` with `factoryPanelRoutes(&window)` (a plain QWidget with no `AiConnectionWiring`); replace `switchable` with a wrapper that calls the studio resolver and wraps the returned route in the existing `GuardedMock` when `gGuarded` is set; keep `mockOnly` only for the runner-level calls (around 620-625) with a comment that no page is built there
- [ ] T005 Update `runRouteUnavailableAndFlags` in tests/gui/test_factory_panel.cpp to the studio resolver's codes: a Claude Code arm with no connected Claude Code refused `factory.cli_missing`, an API arm refused `factory.route_unavailable`, no attempt folder written; run test_factory_panel: all existing slots pass

## Phase 3: User Story 1 - What I read is what I approve (P1) MVP

**Goal**: the page renders pilot rows, pilot count, purpose and USD-eq cap from the pinned plan and refuses a Pilot box that differs.
**Independent Test**: slot `runPagePilotIsThePinnedPilot`.

### Tests (write first; must fail on current code)

- [ ] T006 [US1] Add slot `runPagePilotIsThePinnedPilot` in tests/gui/test_factory_panel.cpp: plan `run` with pilot 1 on page A; on page B (same folder) set Pilot to 2 and Plan -> false, `lastCode()` = `factory.pilot_pinned`, text names 1 and 2, `planSha()` empty, `approve()` refused, no `consent.json`; set Pilot to 1 and Plan -> one row with "pilot" in the pilot column, caps label contains "pilot 1" and "USD-eq cap none", `planSha()` equals the sha256 of `run.json`; approve and start -> cell 1 replied, cells 2-3 not sent, `factory.pilot_hold`
- [ ] T007 [US1] Add a case with a pinned USD-eq cap (plan the folder through `fac::runFactory` with `RunOptions::caps` set, as `factory plan` does) and require the caps label to name that cap, in tests/gui/test_factory_panel.cpp
- [ ] T008 [US1] Build and run test_factory_panel; record in the converge notes that T006 fails on the unfixed code (two pilot rows, "pilot 2")

### Implementation

- [ ] T009 [US1] Add `pinnedPilot` (int, 0 = none), `pinnedPurpose` (string) and `pinnedCaps` (Json, null when none) to `RunResult` in include/midigenesis/ai/factory.h (388-399) and fill them from `pin.value()` in src/ai/factory/factory_run.cpp before the dry-run return (858-869) and on the other returns
- [ ] T010 [US1] In `FactoryRunPage::plan()` (src/gui/factory_run_page.cpp 313-352) refuse `factory.pilot_pinned` (owner wording, contracts/run-page-plan.md) when `pinnedPilot != pilot_->value()`, leaving no plan shown; otherwise fill the pilot column from `pinnedPilot` (332) and the caps line from the pin (337-341) with purpose and USD-eq cap ("none" when null)
- [ ] T011 [US1] Run test_factory_panel: T006 and T007 pass

## Phase 4: User Story 2 - Changing a box after the plan withdraws it (P1)

**Goal**: box changes withdraw the plan; Start and rerun need a matching shown plan.
**Independent Test**: new checks in `runPlanApproveStartRerun` and `approvalNamesRestartAndCoversReruns`.

### Tests (write first)

- [ ] T012 [US2] In tests/gui/test_factory_panel.cpp `runPlanApproveStartRerun`: after Plan, change Jobs: `planSha()` empty, `approve()` and `start()` refuse `consent.required`, no attempt folder; Plan again: caps label shows the new jobs. Repeat for Pilot (pinned folder: refused per FR-002) and Cell cap
- [ ] T013 [US2] Add a check that a page which never pressed Plan refuses Start and rerun with `consent.required` even when the folder holds a valid `consent.json`, and that `consent.json` is byte-identical afterwards, in tests/gui/test_factory_panel.cpp; adjust `runPageTypedFiguresHonourTheStoredHold` (around 814-880) so it plans before starting if it does not already

### Implementation

- [ ] T014 [US2] Record the shown plan (plan sha, pilot, jobs, cell cap, run folder) in src/gui/factory_run_page.h/.cpp after a successful Plan; connect `valueChanged` of `pilot_`, `jobs_`, `cap_` to clear it with the table and request view (as at 232-236) and set the owner-wording state line
- [ ] T015 [US2] In `FactoryRunPage::launch()` (src/gui/factory_run_page.cpp 432) refuse `consent.required` with the owner-wording text before any route is resolved when no plan is shown or `options()` differs from the shown values
- [ ] T016 [US2] Run test_factory_panel: all slots pass

## Phase 5: User Story 3 - The tests use the studio's own resolver (P2)

- [ ] T017 [US3] Add an approval-gate case through the studio resolver with a Claude Code arm after approval: Start refused `factory.cli_missing`, no attempt folder, no other route tried, in tests/gui/test_factory_panel.cpp
- [ ] T018 [US3] Search tests/gui for other `FactoryRunPage(` constructions with stub resolvers and move them to `factoryPanelRoutes` (or state in a comment why a runner-level stub is kept)

## Phase 6: Polish and cross-cutting

- [ ] T019 Targeted tests (cycle-time rule 2) after the final `git merge main`, through the test token: `ctest --preset agent-ninja-release -R "^test_factory_panel$" -j 8`, the studio suite (src/gui changed) and the factory runner tests touched by T009 (`ctest -R "factory"`), and `ctest --preset agent-ninja-product` because tests/ and CMake files changed
- [ ] T020 [P] Regenerate generated lists if the GUI text catalog or source lists are generated, in a separate last commit
- [ ] T021 Write converge notes: what ran, that T006 failed before the fix, and the open owner decisions (OD-4720-1 pin jobs and cell cap in run.json; owner wording of the new texts)

## Dependencies

- T001-T002 first; Phase 2 (T003-T005) before every story (all page tests use the studio resolver).
- US1 before US2 (both edit factory_run_page.cpp and the same test file). US3 after Phase 2; T017 may run beside US1.

## Parallel examples

- T009 (runner, Qt-free) beside T006-T007 (tests).
- T017 beside Phase 3.

## Implementation strategy

MVP is Phase 2 plus US1 (the approved pilot equals the shown pilot). US2 binds jobs and the cell cap; US3 completes the
resolver coverage. Commit after each phase.
