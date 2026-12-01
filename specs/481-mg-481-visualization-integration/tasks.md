# Tasks: MG-481 Visualization integration

**Input**: spec.md, plan.md, data-model.md, research.md
**Tests**: required (the integration checks are the deliverable; red phase recorded).

## Phase 1: Setup

- [X] T001 Register `core.visualization_integration` (pass regex "visualization_integration_check: OK") and link `test_visualization_integration` to mg_workspace_qt and Qt6::Sql in tests/agent_controls.cmake
- [X] T002 [P] Register source S867 in docs/research/sources.json and docs/research/source-register.md; write docs/round3/research/mg-481-visualization-integration.md

## Phase 2: Foundational

- [X] T003 Write tests/core_standalone/visualization_fixture.h: seeded scenario (FR-001), history fingerprint (session, task and workspace-id subjects), durable task map
- [X] T004 Write tests/core_standalone/visualization_integration_check.cpp and tests/gui/test_visualization_integration.cpp against the fixture; record the red phase in .autonomy/evidence/MG-481/ (fixture stubbed to fail)

## Phase 3: User Story 1 - Every task exactly once (P1)

- [X] T005 [US1] Map MG-477 filters, MG-478 queue, MG-479 apply plan, MG-480 dashboard, MG-454 inbox, MG-473 handoffs, MG-474 conflicts, MG-475 results, MG-472 findings, MG-476 stage history against the durable map in the core check (FR-002, SC-001)

## Phase 4: User Story 2 - Close, reopen, same history (P1)

- [X] T006 [US2] Restart (new services, restart rule) and compare history fingerprints: after = before + exactly the 2 restart transitions (+ session status); views mapped again; read-only reopen maps the same and writes nothing (FR-003, SC-002)

## Phase 5: User Story 3 - No fabricated contributions (P1)

- [X] T007 [US3] Assert every inbox, handoff and result-summary contribution maps to a stored candidate (verifyArtifacts), the recorded conflict is the only one, findings are only recorded findings, tasks without candidates show none, mock labels present, no provider attempts (FR-004, FR-005, SC-003)

## Phase 6: GUI on a real workspace file

- [X] T008 Implement the GUI check: seed on a SQLite file, close, reopen in a new store, restart rule, build the merged panels (filters, queue, role settings, dashboard, findings, handoffs, conflicts, results, stage history) and check rows per task and nothing written (FR-002..FR-005)

## Phase 7: Polish

- [X] T009 Release build, targeted ctest (both checks plus every MG-477..480 and MG-472..476 test), core-only Release build and ctest, research check; logs and README in .autonomy/evidence/MG-481/ with the divergence note for MG-467..471 (FR-006)

## Dependencies

T001 -> T003 -> T004 -> US1 -> US2 -> US3 -> T008 -> T009.

## Test to requirement map

| Test | Requirements |
|---|---|
| core.visualization_integration | FR-001..FR-005, SC-001..SC-003 |
| test_visualization_integration | FR-002..FR-005 on an on-disk workspace |
| evidence README divergence note | FR-006 |

Keyboard operation of each view is covered by its own panel test (MG-472..480); the integration test reads the views.

## Optional real validation (not automated, not claimed)

Owner walkthrough of the agent views on a real song once the shell docks them.

## Phase 8: Convergence

- [X] T010 Map the merged MG-468 task cards (roleTaskCardsFor), MG-469 progress map (progressMapFor) and MG-470 timeline events (taskTimelineFor) in tests/core_standalone/visualization_integration_check.cpp: every durable task exactly once with its durable state, every stored candidate shown as a proposal marker and nothing else, before and after reopening, per FR-002 / SC-001 / FR-004 (partial)
- [X] T011 Update .autonomy/evidence/MG-481/README.md: MG-467..471 are merged now, so FR-006 divergence notes shrink to what stays unmapped (the MG-467 catalog lists roles, not tasks; the MG-471 badge is embedded in cards), per FR-006 (partial)
