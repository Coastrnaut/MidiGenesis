# Tasks: Region locks that can't be read are not answered with "Unlock it" before a request to an AI

**Input**: Design documents from `/specs/5098-mg-5098-unreadable-locks-advice/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/message.md, quickstart.md; MG-4740, MG-4883 and MG-4362 US7 joined

**Tests**: asked for (project rules): each is shown red by its plant.

**A box is ticked only from a named log.**

## Phase 1: Setup

- [ ] T001 Register `backlog.mg_5098.compose_claude_and_local` in tests/qt/CMakeLists.txt

## Phase 2: Foundational - the words in one place (FR-003)

- [ ] T002 The reason and the function for the ways out in include/midigenesis/core/region_locks.h and src/core/region_locks.cpp
- [ ] T003 `compileOverSong` in src/orchestration/session_locks.cpp takes its reason from there
- [ ] T004 `LockInTheWay::wayOut` in src/gui/lock_in_the_way.h takes the ways out from there; its messages stay word for word

## Phase 3: User Story 1 - The message names a way out that works (P1)

**Independent test**: `core.lock_send_check` and `backlog.mg_5098.compose_claude_and_local`

- [ ] T005 [US1] In tests/core/test_lock_send_check.cpp: the words for a new song and for a part, also with a locked track beside; after the entry is removed (the function that the Region locks panel calls; the press itself is tested in MG-4362 US7) the request may go out
- [ ] T006 [P] [US1] In tests/core/test_ai_verbs.cpp: a new song, a part and chosen fields in the AI panel's request
- [ ] T007 [P] [US1] In tests/core/test_proof_e_flow.cpp: the one-sentence song, with no request sent
- [ ] T008 [P] [US1] In tests/core_standalone/contextual_actions_check.cpp: an action on a selection, also when all its tracks are locked
- [ ] T009 [US1] In tests/gui/test_mg4883_compose_asks_locks.cpp: Compose at the press, before the first request and before a repair, with Claude and with a local model (MOCK); after the entry is removed the request goes out
- [ ] T010 [US1] Both refusals in src/workspace/lock_send_check.cpp use the new words when the region locks can't be read; its header says so
- [ ] T016 [US1] The earlier refusal of `resolveContextTarget` in src/orchestration/contextual_actions.cpp, "every track in the target is locked", uses the new words too (analyze C1)

## Phase 4: User Story 2 - Locks that can be read are answered as before (P1)

- [ ] T011 [US2] No expected word of MG-4740, MG-4883 and MG-4362 US7 is changed in tests/; their tests pass

## Phase 5: Polish

- [ ] T012 Run the plants of quickstart.md; each turns its test red
- [ ] T013 Run the tests of quickstart.md step 1 green on the final commit
- [ ] T014 The new places are on the owner's wording list (contracts/message.md)
- [ ] T015 Outside reader: checklists/requirements.md and checklists/messages.md

## Dependencies

T002 before T003, T004, T010 and T016. T005 to T009 are written before T010 and T016. T011 to T013 need a build.

## Parallel example

T006, T007 and T008 are in different files.

## Implementation strategy

US1 is the feature; US2 keeps the rest as it is. Both are joined together.
