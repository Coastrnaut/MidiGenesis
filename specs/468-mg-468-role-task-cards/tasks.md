# Tasks: MG-468 Role task cards

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/task-cards.md
**Tests**: required (test-first); red log in `.autonomy/evidence/MG-468/red-phase.log` before implementation.

## Phase 1: Setup

- [X] T001 [P] Research notes and sources S841, S842 in `docs/round3/research/mg-468-role-task-cards.md`, `docs/research/sources.json`, `docs/research/source-register.md`, `docs/round3/research/research-review.md`
- [X] T002 Register `core.agentviz_task_cards` in `tests/agentviz.cmake`

## Phase 2: Foundational

- [X] T003 Header `include/midigenesis/orchestration/role_task_cards.h` per contracts/task-cards.md with a stub `src/orchestration/role_task_cards.cpp` (empty cards) so the tests compile and fail

## Phase 3: User Story 1 - one card per task (P1)

Independent test: every field equals the stored rows (oracle reads task rows back from the store).

- [X] T004 [US1] Core check `tests/core_standalone/agentviz_task_cards_check.cpp`: memory-store session (planSongDag one section), reassigned provider task (version 2, tracks ["Bass"]), running with dispatch intent, two attempts (one journal-linked to a provider-ledger row with model label, usage 120/300 and cost 1500, currency "USD"; one with unknown usage), an offline candidate on a succeeded task; oracle from the stored rows; queue order; card follows a changed record; missing session refused; zero writes (FR-001..FR-007, FR-009, SC-001, SC-003)
- [X] T005 [US1] Implement `buildTaskCard`, `TaskBudgetView::text`, `TaskLastResult::text`, `TaskCard::lines/text/title/modelText`, `roleTaskCardsFor` (one reader for session, attempts, journal, ledger and budget rows, released before `listCandidates`) in `src/orchestration/role_task_cards.cpp`

## Phase 4: User Story 2 - honest unknowns and mocks (P1)

- [X] T006 [US2] Extend the check: a mock-provider candidate gives "mock provider (protocol test, not a real model)" and never "model <label>"; unknown usage worded "usage unknown for 1 attempt" with no number; no `%` or estimate in any card; title starts with the state symbol (FR-003, FR-005, FR-007, SC-002)
- [X] T007 [US2] Add the nine MG-357 state cues (distinct symbols, status tokens) to `src/orchestration/agent_viz.cpp`; the MG-467 "assigned" symbol becomes ◆ so no two cues share a symbol; extend `core.agentviz_role_catalog` cue uniqueness over all cue words

## Phase 5: User Story 3 - cards of one role (P2)

- [X] T008 [US3] GUI test `tests/gui/test_role_task_cards_panel.cpp` on an on-disk SQLite workspace: legacy note; one card per task; role filter (harmony -> 1 card; All roles -> all); session switch; keyboard Down moves the card; `cardActivated` on Enter carries the task id; naming defects empty; no writes (FR-008, FR-010, FR-011, SC-004)
- [X] T009 [US3] Implement `src/gui/role_task_cards_panel.{h,cpp}` (session combo newest first, role filter, card list with token colours, Refresh, status; keep choices across refresh)

## Phase 6: Polish and verification

- [X] T010 Release build, targeted ctest (`agentviz|task_cards|role_catalog`), core-only Release build and test; logs in `.autonomy/evidence/MG-468/`
- [X] T011 [P] `python -I scripts/research_check.py`; `ctest --preset windows-msvc-release -R "^(governance|docs)\."`

Optional real validation: none (no provider is called; cards show stored records only).

## Dependencies

T002, T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010. T001 and T011 independent. MVP: US1 + US2.
