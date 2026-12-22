---
description: "Task list for MG-2524 Extends MG-468 Role task cards"
---

# Tasks: MG-2524 Extends MG-468 Role task cards

**Input**: Design documents from `specs/2524-mg-2524-extends-mg-468-role-task-cards/`

**Tests**: required by the ledger acceptance (backlog.r8_251.ac01, backlog.r8_251.ac02).

**Feature CTest regex**: `^(backlog\.r8_251\.ac0[12]|core\.agentviz_task_cards)$`

**Planted faults** (planted inside the test driver, never by a switch in product code):
- F1 (ac01): the driver also builds the card set through the MG-468 route (`listCandidates` whole-task read) and expects it to fail on the damaged store, proving the fixture is damaged; then it expects the new route to load all cards. A build where `roleTaskCardsFor` still returns the candidate error fails ac01.
- F2 (ac02): the driver checks that the grouped text differs from the flat `TaskCardSet::text()` and has the expected headings; a flat listing (the MG-468 screen) fails ac02.

## Phase 1: Setup

- [ ] T001 Add the driver tests/core_standalone/task_cards_ext_check.cpp (modes `ac01`, `ac02`; prints `task_cards_ext_check <mode>: OK`), modelled on tests/core_standalone/agentviz_task_cards_check.cpp
- [ ] T002 Register `backlog.r8_251.ac01` and `backlog.r8_251.ac02` in tests/core/CMakeLists.txt (link mg_core, PASS_REGULAR_EXPRESSION `task_cards_ext_check ac0N: OK`, TIMEOUT 300)

## Phase 2: Foundational

- [ ] T003 Add `listCandidatesEach(ws::WorkspaceService&, const ws::TaskId&)` returning one `Result<StoredCandidate>` per candidate record of the task, in `recordsOf` order, to include/midigenesis/orchestration/candidate_store.h and src/orchestration/candidates/candidate_store.cpp; `listCandidates` unchanged

## Phase 3: User Story 1 - unreadable result row (P1)

**Goal**: one unreadable result never hides other cards. **Independent test**: `backlog.r8_251.ac01`.

- [ ] T004 [US1] Add `struct TaskResultUnreadable {std::string code, record, text;}` and `std::optional<TaskResultUnreadable> unreadable` to `TaskLastResult` in include/midigenesis/orchestration/role_task_cards.h; when set: `present = true`, `provenance = "result unreadable"`, `mock = false`, `model = ""`
- [ ] T005 [US1] In `roleTaskCardsFor` (src/orchestration/roles/role_task_cards.cpp) replace `if (!cands.ok()) return cands.error();` by: on failure call `listCandidatesEach`; keep readable candidates; add one unreadable `TaskLastResult` per failed record (code, record hash) in stored order; mark `lastResult` unreadable when the newest record failed (no fallback to an older one); session and attempt read failures still return their errors
- [ ] T006 [US1] Card text: `last result: unreadable (<code>) <record>` in `TaskLastResult::text()` and `TaskCard::lines()`; readable cards byte-identical to MG-468 (src/orchestration/roles/role_task_cards.cpp)
- [ ] T007 [US1] Driver ac01 in tests/core_standalone/task_cards_ext_check.cpp: session of 3 tasks with mock candidates; damage task 2's candidate blob; 3 cards load; cards 1 and 3 equal the undamaged build's text; card 2 has the unreadable row; a task with an older readable and a newer damaged candidate lists both and marks the last result unreadable; a session where every candidate is damaged still loads every card with its unreadable row; a damaged session record still fails with the MG-468 error; store bytes identical before and after; fault F1

## Phase 4: User Story 2 - grouped task screen (P2)

**Goal**: tasks grouped by song section. **Independent test**: `backlog.r8_251.ac02`.

- [ ] T008 [US2] Add `struct TaskCardGroup {std::string heading; int startBar; std::vector<const TaskCard*> cards; std::size_t count, done;}`, `struct TaskCardGroups {std::vector<TaskCardGroup> groups; std::string text() const;}` and `TaskCardGroups groupTaskCards(const TaskCardSet&, const std::vector<Section>& sections)` to include/midigenesis/orchestration/role_task_cards.h
- [ ] T009 [US2] Implement in src/orchestration/roles/role_task_cards.cpp: "Whole song" first (`regionScope.song`), then sections by `startBar` (a card goes to the section whose bars `startBar..startBar+bars-1` contain `regionScope.fromBar`), heading `<label>, bars <a>-<b>`, then "Other regions"; queue order inside groups; `done` counts `TaskState::Succeeded`; empty groups omitted; no tasks → `No tasks in this session`
- [ ] T010 [US2] Driver ac02 in tests/core_standalone/task_cards_ext_check.cpp: 5 tasks (2 on Verse 1, 1 Chorus, 1 whole song, 1 unknown label), two sections both labelled "Chorus" told apart by bars, a region spanning two sections placed by its start; counts and order; empty session text; fault F2

## Phase 5: Polish

- [ ] T011 Honesty-reasons entry for the driver in tests/r6/end_user_paths/honesty-reasons.json; core-step-dropped rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops the tests
- [ ] T012 Run the feature regex `^(backlog\.r8_251\.ac0[12]|core\.agentviz_task_cards)$` plus `^governance\.(interface_index|r6_test_honesty)$` through the test token
- [ ] T013 Record the split MG-2524 part 2 (studio heading drawing in src/gui/role_task_cards_panel.cpp, studio window slot) in the spec notes and report it to the lead

## Dependencies

T001-T003 first; US1 (T004-T007) and US2 (T008-T010) independent (shared driver: run T007 before T010). Polish last.

## Implementation Strategy

MVP: US1. Then US2. No provider calls.
