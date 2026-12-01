# Tasks: MG-480 Reviewer dashboard

**Input**: spec.md, plan.md, data-model.md, contracts/reviewer-dashboard.md, research.md
**Tests**: required (test-first, red-phase log).

## Phase 1: Setup

- [X] T001 Register `core.reviewer_dashboard` (pass regex "reviewer_dashboard_check: OK") in tests/agent_controls.cmake
- [X] T002 [P] Register source S866 (reuse S807) in docs/research/sources.json and docs/research/source-register.md; write docs/round3/research/mg-480-reviewer-dashboard.md

## Phase 2: Foundational

- [X] T003 Declare the contract in include/midigenesis/orchestration/reviewer_dashboard.h with failing stubs in src/orchestration/reviewer_dashboard.cpp
- [X] T004 Write tests/core_standalone/reviewer_dashboard_check.cpp (sections fixture with a deviating bar region, sessions on main and on a draft, review tasks in several states, kept critique.round records written with the MG-374 codec: one citing a measured finding, one citing an absent finding, empty song) and tests/gui/test_reviewer_dashboard_panel.cpp; record the red phase in .autonomy/evidence/MG-480/

## Phase 3: User Story 1 - Unresolved measured findings (P1)

- [X] T005 [US1] Implement buildReviewerDashboard measurement: branch head snapshot, critique(criticInputFrom(snapshot)) default options, findings with sections by bar overlap ("1-based bars"), unknown metrics as notMeasured, counts as list sizes, basis text; verifyDashboardFindings via verifyFindingCitation (FR-001, FR-002, FR-005, FR-006)

## Phase 4: User Story 2 - Coverage (P1)

- [X] T006 [US2] Implement coverage rows per section (or "whole song"): review-kind tasks of sessions on the branch, status precedence "reviewed_current > reviewed_older > pending > failed > none", task ids (FR-003)

## Phase 5: User Story 3 - Earlier critique (P2)

- [X] T007 [US3] Read critique.round events of those sessions' tasks; kept rounds whose citation (metric, kind, track, bar) is not measured now -> resolved; measured ones -> targetedBy; damaged records -> notes (FR-004)

## Phase 6: User Story 4 - Panel (P2)

- [X] T008 [US4] Implement src/gui/reviewer_dashboard_panel.{h,cpp}: branch chooser, basis label, counts, coverage tree, findings tree, not-measured list, Refresh Alt+U, status (FR-008)

## Phase 7: Polish

- [X] T009 [P] Capability map rows in docs/round3/ux/capability-map.md
- [X] T010 Release build, targeted ctest (core.reviewer_dashboard, test_reviewer_dashboard_panel, regressions: independent critic, durable critique, earlier MG-477..479 checks), core-only Release build and ctest, research and ux checks; logs and README in .autonomy/evidence/MG-480/ (divergence: MG-472 findings view not merged; this dashboard reads only MG-216/MG-374 measurements)

## Dependencies

T001 -> T003 -> T004 -> US1 -> US2 -> US3 -> US4 -> polish.

## Test to requirement map

| Test | Requirements |
|---|---|
| core.reviewer_dashboard verification and counts | FR-001, FR-002, FR-005, SC-001, SC-002 |
| core.reviewer_dashboard coverage oracle | FR-003, SC-003 |
| core.reviewer_dashboard critique rounds | FR-004 |
| core.reviewer_dashboard wording scan, events unchanged | FR-006, FR-007, SC-004 |
| test_reviewer_dashboard_panel | FR-008 |

## Optional real validation (not automated, not claimed)

Owner review of the wording in the studio once docked; no human listening is implied.

## Phase 8: Convergence

- [X] T011 Assert in tests/core_standalone/reviewer_dashboard_check.cpp the pending, failed and none coverage statuses on a branch whose review tasks are only running or cancelled per FR-003 (partial)
- [X] T012 Assert in tests/core_standalone/reviewer_dashboard_check.cpp that a damaged critique.round record is reported in notes and ignored per spec Edge Cases (partial)
- [X] T013 Assert in tests/core_standalone/reviewer_dashboard_check.cpp that a song without sections has one "whole song" coverage row per spec Edge Cases (partial)
