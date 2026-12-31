# Tasks: A paid plan that is stored can be taken up later

**Input**: Design documents from `specs/4416-mg-4416-paid-plan-stored-but-not-taken-up-can-be-taken-up-later/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/waiting-plan.md; **MG-4363 is merged**; MG-4378 before or after (its check stands before the plan step)

**Tests**: asked for by the task; written before the code and seen red. They go through the command (in-process, stand-in provider, a store that fails at a chosen write) and the window (offscreen).

**Planted faults**: one patch each, kept outside the repository.

## Phase 1: Setup

- [ ] T001 Read the plan step of src/cli/studio/studio_song.cpp and the failing store of tests/cli/studio/song/paid_answer_check.cpp as merged; correct plan.md where a line or a name differs
- [ ] T002 Look in specs/4363-mg-4363-paid-answer-survives whether MG-4363 has passed; if so, the changed sentence of its FR-010 is recorded in its amendments folder by the builder

## Phase 2: Find the waiting plan (all stories of the command need it)

- [ ] T003 The local function that gives the waiting plan, the damaged one and the newer request in src/cli/studio/studio_song.cpp (data-model.md, table of states)

## Phase 3: User Story 1 - The paid plan is used, not bought again (P1)

**Goal**: 0 requests and 0 attempts from a failed record to the song. **Independent test**: `core.mg4416.taken_up`.

- [ ] T004 [US1] Cases in tests/cli/studio/song/paid_answer_check.cpp, registered in tests/core/CMakeLists.txt as `core.mg4416.taken_up`: every store write after the arrival fails once, then `--resume` with and without `--provider`; requests, attempts, plan compared with the one that arrived, differences from the
  brief, source; the record fails again; `--dry-run`; `--plan-prompt`; a plan repaired and a plan approved in the studio; `--until review --plan-out` in a song that holds AI notes (after MG-4378); the failed command's sentence; song status (FR-001, FR-002, FR-008, FR-009)
- [ ] T005 [US1] Take the plan up in src/cli/studio/studio_song.cpp (FR-001, FR-002)
- [ ] T006 [US1] `storedPlan` and the true sentence in src/cli/studio/studio_core.h and src/cli/studio/studio_core.cpp, set in src/cli/studio/studio_song.cpp (FR-008)
- [ ] T007 [US1] `waiting_plan` and the note of song status in src/cli/studio/studio_song.cpp (FR-009)

## Phase 4: User Story 2 - Nobody pays twice without knowing (P1)

**Goal**: no request while a plan waits, unless its ID is given. **Independent test**: `core.mg4416.second_payment`.

- [ ] T008 [US2] Cases in tests/cli/studio/song/paid_answer_check.cpp as `core.mg4416.second_payment`: `--abandon-uncertain` (0 requests, song unchanged, both ways in the message); the right ID (1 request, `abandoned`); a wrong ID; no plan waiting; the new request refused by
  consent and by the budget, failed, and unknown, then `--resume` takes the first plan (FR-005, FR-006, FR-007)
- [ ] T009 [US2] Option `--abandon-stored-plan ID` with the help text of contracts/waiting-plan.md, code `studio.song.plan_stored` with exit 7, in src/cli/studio/studio_core.cpp and the schema in src/cli/studio/studio_song.cpp
- [ ] T010 [US2] The refusals and `set_aside`, saved with the new request's ID, in src/cli/studio/studio_song.cpp

## Phase 5: User Story 3 - A damaged or refused plan is never used (P1)

**Goal**: 0 songs from a broken plan. **Independent test**: `core.mg4416.damaged_plan` and the slot damagedPlan of tests/gui/test_ai_song_flow.cpp.

- [ ] T011 [US3] Cases in tests/cli/studio/song/paid_answer_check.cpp as `core.mg4416.damaged_plan`: the plan's text missing, its parts missing, its parts changed; a damaged newer plan with a readable one set aside; a refused plan and an unknown outcome with today's words (FR-003, FR-004)
- [ ] T012 [US3] The refusal of a damaged plan in src/cli/studio/studio_song.cpp
- [ ] T013 [P] [US3] Slot damagedPlan in tests/gui/test_ai_song_flow.cpp: a song folder whose newest plan can't be read; open the flow: step Plan, the sentence, 0 requests, the page still answers (FR-010)
- [ ] T014 [US3] The step Plan for a plan that can't be read in src/composer/ai_song_flow.cpp and the guard in src/gui/ai_song_flow.cpp

## Phase 6: Pages and proof

- [ ] T015 [P] docs/cli/README.md: waiting plan, both options, the changed last sentence of the MG-4363 part; the generated command list and reference (FR-012)
- [ ] T016 Register backlog.mg_4416.ac01 to ac04 in tests/core/CMakeLists.txt
- [ ] T017 Planted faults, each seen red in exactly the check that spec.md names: today's refusal; a new offline plan without `--provider`; no check for damage; every outcome counts as waiting; today's second request; the ID not compared; the first plan forgotten; today's sentence; status without
  the sentence; today's step Review
- [ ] T018 Targeted run: the expression of quickstart.md, and `^core\.mg4205\.`; the checks of the plan request's text stay green without a change (FR-011)
- [ ] T019 Converge: a table of each FR, SC and AC to file:line and check in specs/4416-mg-4416-paid-plan-stored-but-not-taken-up-can-be-taken-up-later/converge.md

## Dependencies

T001, T002 -> T003 -> (T004 -> T005 -> T006, T007) -> (T008 -> T009 -> T010) -> (T011 -> T012). T013 -> T014 needs only T001. T015, T016 after the code; T017, T018, T019 last.

**Parallel**: T013 and T014 beside phases 3 and 4 (other files); T015 beside T016.

## Implementation strategy

User Story 1 alone already ends the needless payment. User Story 2 has to follow in the same merge, because without it `--abandon-uncertain` still pays at once.
