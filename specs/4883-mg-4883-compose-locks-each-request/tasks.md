# Tasks: Compose with an AI looks at the locks first

**Input**: Design documents from `specs/4883-mg-4883-compose-locks-each-request/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/compose-locks.md

**Tests**: asked for; stand-in models only. A box is ticked only from a log or an outside reader's written report.

## Phase 1: Setup

- [ ] T001 Read the order of the questions and MG-4843's `composePlace()` in src/gui/mainwindow.cpp at 6ce317f03b

## Phase 2: Foundational

- [ ] T002 Add `kComposeLockedCode` = `compose.locked` and `ProviderResponse::locked` in include/midigenesis/ai/ai.h; pass the message on in src/ai/provider/provider.cpp and src/qt/provider_factory.cpp
- [ ] T003 Return the refusal without an offline plan in `requestPlan` and `planWithFallback` (src/ai/ai.cpp) and in `planWithStructuredFallback` (src/ai/provider/structured.cpp)
- [ ] T004 Add `ProviderChain::stateLastCheck` in include/midigenesis/qt/provider_factory.h and use it in `send` for each request without its own question in src/qt/provider_factory.cpp

## Phase 3: User Story 1 - A locked song costs no request (P1)

**Goal**: OK on a locked song sends nothing and names the lock. **Independent test**: `backlog.mg4883.ac01_locked_song`.

- [ ] T005 [US1] Write `lockedSongSendsNothing` for Claude and a local model in tests/gui/test_mg4883_compose_asks_locks.cpp
- [ ] T006 [US1] Ask `composeLock()` after the private mark and before everything else in both ways of Compose in src/gui/mainwindow.cpp

## Phase 4: User Story 2 - A lock set in the meantime stops the next request (P1)

**Goal**: the job asks again right before each request. **Independent test**: `backlog.mg4883.ac02_before_the_request`, `ac03_before_the_repair`, `ac05_closed_window`.

- [ ] T007 [US2] Write `lockBeforeTheRequest`, `lockBeforeTheRepair` and `closedWindowIsNotAsked` in tests/gui/test_mg4883_compose_asks_locks.cpp
- [ ] T008 [US2] Give both jobs `composeLockCheck()` through `stateLastCheck`, set `gone_` first in the destructor, and show the refusal's own words at the end of the job in src/gui/mainwindow.cpp

## Phase 5: User Story 3 - Nothing is refused without need (P2)

**Goal**: another open song doesn't stop the request. **Independent test**: `backlog.mg4883.ac04_another_song`, `ac07_undo_keeps_the_question`.

- [ ] T009 [US3] Write `anotherSongsLockDoesNotStopIt` and `undoDoesNotSkipTheLock` in tests/gui/test_mg4883_compose_asks_locks.cpp and compare song, folder and branch of `composePlace()` in `composeLockCheck()` in src/gui/mainwindow.cpp

## Phase 6: Polish

- [ ] T010 Register the tests in tests/qt/CMakeLists.txt; lock during the request in `lockInTheClassicWindow` of tests/gui/test_mg4802_paid_plan_kept.cpp
- [ ] T011 Build `mg_studio_tests` and run the tests of quickstart.md
- [ ] T012 Run the planted faults (press, last, offline, other, gone) and note the red tests of each
- [ ] T013 Run the area tests
- [ ] T014 Renew the generated lists in a last commit of their own

## Dependencies

T001 before all; T002 to T004 before T008; US1 needs only T001; US3 follows T008; T011 to T014 come last, in this order.

## Parallel example

T005 and T002 touch different files and can be written side by side.

## Implementation strategy

US1 alone stops the common case. US2 closes the time between the press and the request; US3 keeps it from refusing too much.

## Phase 7: Convergence

- [ ] T015 End the plan with nothing in its place for a `private.*` refusal in `requestPlan`/`planWithFallback` (src/ai/ai.cpp), passing its code and message on in src/ai/provider/provider.cpp and src/qt/provider_factory.cpp per FR-011 (partial)
- [ ] T016 Show the reason of the private mark in the words of FR-005 at the end of the job, for both ways, in src/gui/mainwindow.cpp per US2/AC4 (partial)
- [ ] T017 Test a private mark set before the first and before the second request, for Claude and a local model, in tests/gui/test_mg4883_compose_asks_locks.cpp, and plant the fault per SC-006 (missing)
