# Tasks: MG-463 Cost and token view

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cost-token-view.md, quickstart.md
**Tests**: required (constitution V; red log before implementation).

## Phase 1: Setup

- [X] T001 Register `core.cost_token_view` (cost_token_view_check, mg_core, PASS_REGULAR_EXPRESSION "cost_token_view_check: OK") in tests/composer_controls.cmake
- [X] T002 Add include/midigenesis/workspace/cost_token_view.h exactly as in contracts/cost-token-view.md and a stub src/workspace/cost_token_view.cpp (empty view, "0" formatting)

## Phase 2: Foundational (tests first)

- [X] T003 Write tests/core_standalone/cost_token_view_check.cpp (memory store): session budget "song-a" with limits (10 requests, 5,000 input, 5,000 output, no cost limit) and a role budget; attempts: completed priced (reported usage, cost), completed unpriced (reported usage, no cost), failed_sent without usage, uncertain (recovered), cancelled before dispatch, failed_unsent, and one still reserved; an independent oracle recomputes charges from the stored records by the MG-485 data-model rules
- [X] T004 Record the failing run in .autonomy/evidence/MG-463/red-phase.log

## Phase 3: User Story 1 - attempts, reported vs estimated (P1)

- [X] T005 [US1] Assert every attempt row (state name, charge, tokenSource, costSource, open) equals the oracle (FR-001, FR-002, SC-002)
- [X] T006 [US1] Assert unknown costs format as "unknown", totals text contains "lower bound" and the unknown count, and no row or total prints "0" for an unknown cost (FR-003, FR-004, SC-001)
- [X] T007 [US1] Implement costTokenView rows, totals and formatCostMicros/totalsText in src/workspace/cost_token_view.cpp (one read snapshot; reuse attemptCharge and sumUsage)

## Phase 4: User Story 2 - remaining caps (P1)

- [X] T008 [US2] Assert cap rows for session and role: limit or none, settled, held (the reserved attempt), remaining = max(0, limit - all charges); unlimited reads "no limit"; with a cost limit and a priced and an estimate-only budget, upper-bound flag correct (FR-005)
- [X] T009 [US2] Implement cap rows and capText

## Phase 5: User Story 3 - no reset (P1)

- [X] T010 [US3] Assert provider shares per profile; an attempt at a second profile in the same period increases session totals and decreases remaining (FR-006)
- [X] T011 [US3] Assert budgetPeriods lists audit, renewal (from/to) and configured labels, de-duplicated, with exists flags; after renewSession the old period's view is unchanged (FR-007)
- [X] T012 [US3] Assert the view writes nothing (event and attempt counts unchanged) and the empty label case (budgetExists false) (FR-008, SC-004)
- [X] T013 [US3] Implement shares and budgetPeriods

## Phase 6: User Story 4 - composer panel (P2)

- [X] T014 [US4] Write tests/gui/test_cost_token_panel.cpp over a real SQLite file: tables show oracle values and labels, "unknown" visible, close/reopen identical text, attempt at a second provider after reopen accumulates, accessible names, refresh writes nothing (FR-009, SC-003, SC-005)
- [X] T015 [US4] Implement src/gui/cost_token_panel.{h,cpp}; add the "Cost and tokens" tab in src/gui/studio_shell.cpp

## Phase 7: Polish

- [X] T016 [P] docs/round3/research/cost-and-token-view.md; S831 in docs/research/sources.json and source-register.md; python -I scripts/research_check.py
- [X] T017 Release build, targeted ctest, core-only build and core ctest; logs in .autonomy/evidence/MG-463/
- [X] T018 Commit (scoped, no attribution)

## Dependencies

Setup -> red -> US1 -> US2 -> US3 -> US4 -> Polish. T016 parallel with any phase.

## Real validation (optional, separate)

Comparing the view with a real provider's console billing is owner-optional and not part of this gate (no real calls).
