# Tasks: Compose with an AI looks at the locks first

**Input**: Design documents from `specs/4883-mg-4883-compose-locks-each-request/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/compose-locks.md

**Tests**: asked for; stand-in models only. A box is ticked only from a log or an outside reader's written report.

## Phase 1: Setup

- T001 ~~Read the order of the questions and MG-4843's `composePlace()` in src/gui/mainwindow.cpp at 6ce317f03b~~ Struck 2026-12-28: a reading step, met in substance (the order is in the Clarifications and equals the code, CHK007), but no log can prove a reading; struck as for MG-1365 T001 (`closeout/box-verdicts-g14.md`, fourth batch, outside reader).

## Phase 2: Foundational

- [x] T002 (outside reader: `closeout/converge-4883-4970-g12.md` at 359e71cd7c, met; every MG-4883 test green in gate 14, MG-1807 run 20261228T230637Z, per `closeout/box-verdicts-g14.md`, fourth batch) Add `kComposeLockedCode` = `compose.locked` and `ProviderResponse::locked` in include/midigenesis/ai/ai.h; pass the message on in src/ai/provider/provider.cpp and src/qt/provider_factory.cpp
- [x] T003 (outside reader: `closeout/converge-4883-4970-g12.md` at 359e71cd7c, met; every MG-4883 test green in gate 14, MG-1807 run 20261228T230637Z, per `closeout/box-verdicts-g14.md`, fourth batch) Return the refusal without an offline plan in `requestPlan` and `planWithFallback` (src/ai/ai.cpp) and in `planWithStructuredFallback` (src/ai/provider/structured.cpp)
- [x] T004 (outside reader: `closeout/converge-4883-4970-g12.md` at 359e71cd7c, met; every MG-4883 test green in gate 14, MG-1807 run 20261228T230637Z, per `closeout/box-verdicts-g14.md`, fourth batch) Add `ProviderChain::stateLastCheck` in include/midigenesis/qt/provider_factory.h and use it in `send` for each request without its own question in src/qt/provider_factory.cpp

## Phase 3: User Story 1 - A locked song costs no request (P1)

**Goal**: OK on a locked song sends nothing and names the lock. **Independent test**: `backlog.mg4883.ac01_locked_song`.

- [x] T005 (outside reader: `closeout/converge-4883-4970-g12.md` at 359e71cd7c, met; backlog.mg4883.ac01_locked_song Passed in gate 14, MG-1807 run 20261228T230637Z, per `closeout/box-verdicts-g14.md`, fourth batch) [US1] Write `lockedSongSendsNothing` for Claude and a local model in tests/gui/test_mg4883_compose_asks_locks.cpp
- [x] T006 (outside reader: `closeout/converge-4883-4970-g12.md` at 359e71cd7c, met; backlog.mg4883.ac01_locked_song Passed in gate 14, MG-1807 run 20261228T230637Z, per `closeout/box-verdicts-g14.md`, fourth batch) [US1] Ask `composeLock()` after the private mark and before everything else in both ways of Compose in src/gui/mainwindow.cpp

## Phase 4: User Story 2 - A lock set in the meantime stops the next request (P1)

**Goal**: the job asks again right before each request. **Independent test**: `backlog.mg4883.ac02_before_the_request`, `ac03_before_the_repair`, `ac05_closed_window`.

- [x] T007 (outside reader: `closeout/converge-4883-4970-g12.md` at 359e71cd7c, met; backlog.mg4883.ac02, ac03 and ac05 Passed in gate 14, MG-1807 run 20261228T230637Z, per `closeout/box-verdicts-g14.md`, fourth batch) [US2] Write `lockBeforeTheRequest`, `lockBeforeTheRepair` and `closedWindowIsNotAsked` in tests/gui/test_mg4883_compose_asks_locks.cpp
- [x] T008 (outside reader: `closeout/converge-4883-4970-g12.md` at 359e71cd7c, met; backlog.mg4883.ac02, ac03 and ac05 Passed in gate 14, MG-1807 run 20261228T230637Z, per `closeout/box-verdicts-g14.md`, fourth batch) [US2] Give both jobs `composeLockCheck()` through `stateLastCheck`, set `gone_` first in the destructor, and show the refusal's own words at the end of the job in src/gui/mainwindow.cpp

## Phase 5: User Story 3 - Nothing is refused without need (P2)

**Goal**: another open song doesn't stop the request. **Independent test**: `backlog.mg4883.ac04_another_song`, `ac07_undo_keeps_the_question`.

- [x] T009 (outside reader: `closeout/converge-4883-4970-g12.md` at 359e71cd7c, met; backlog.mg4883.ac04 and ac07 Passed in gate 14, MG-1807 run 20261228T230637Z, per `closeout/box-verdicts-g14.md`, fourth batch) [US3] Write `anotherSongsLockDoesNotStopIt` and `undoDoesNotSkipTheLock` in tests/gui/test_mg4883_compose_asks_locks.cpp and compare song, folder and branch of `composePlace()` in `composeLockCheck()` in src/gui/mainwindow.cpp

## Phase 6: Polish

- [x] T010 (outside reader: `closeout/converge-4883-4970-g12.md` at 359e71cd7c, met; registration in tests/qt/CMakeLists.txt and backlog.mg_4802.lock_in_the_classic_window Passed in gate 14, MG-1807 run 20261228T230637Z, per `closeout/box-verdicts-g14.md`, fourth batch) Register the tests in tests/qt/CMakeLists.txt; lock during the request in `lockInTheClassicWindow` of tests/gui/test_mg4802_paid_plan_kept.cpp
- [x] T011 (every test of quickstart.md's selection Passed in gate 14, MG-1807 run 20261228T230637Z; outside reader, `closeout/box-verdicts-g14.md`, fourth batch) Build `mg_studio_tests` and run the tests of quickstart.md
- [x] T012 (outside reader: `closeout/reads-plants-a.md` section 1, sha256 269e2aa154; logs plant-MG-4883-n050 to n054 at 1fcc4d9e9d, each red and green again; "gone" is red by the 300 s time limit, because the job and the closing window then wait for each other) Run the planted faults (press, last, offline, other, gone) and note the red tests of each
- [x] T013 (gate 14 product tier "100% tests passed out of 5439", MG-1807 run 20261228T230637Z; outside reader, `closeout/box-verdicts-g14.md`, fourth batch) Run the area tests
- [x] T014 (359e71cd7c comes before lists commit e0f9d1cc16; ux.inventory_drift Passed in gate 14, MG-1807 run 20261228T230637Z; outside reader, `closeout/box-verdicts-g14.md`, fourth batch) Renew the generated lists in a last commit of their own

## Dependencies

T001 before all; T002 to T004 before T008; US1 needs only T001; US3 follows T008; T011 to T014 come last, in this order.

## Parallel example

T005 and T002 touch different files and can be written side by side.

## Implementation strategy

US1 alone stops the common case. US2 closes the time between the press and the request; US3 keeps it from refusing too much.

## Phase 7: Convergence

- [x] T015 (outside reader: `closeout/converge-4883-4970-g12.md` at 359e71cd7c, met; backlog.mg4883.ac06 Passed in gate 14, MG-1807 run 20261228T230637Z, per `closeout/box-verdicts-g14.md`, fourth batch) End the plan with nothing in its place for a `private.*` refusal in `requestPlan`/`planWithFallback` (src/ai/ai.cpp), passing its code and message on in src/ai/provider/provider.cpp and src/qt/provider_factory.cpp per FR-011 (partial)
- [x] T016 (outside reader: `closeout/converge-4883-4970-g12.md` at 359e71cd7c, met; backlog.mg4883.ac06 Passed in gate 14, MG-1807 run 20261228T230637Z, per `closeout/box-verdicts-g14.md`, fourth batch) Show the reason of the private mark in the words of FR-005 at the end of the job, for both ways, in src/gui/mainwindow.cpp per US2/AC4 (partial)
- [x] T017 (outside reader: `closeout/reads-plants-a.md` section 1, sha256 269e2aa154; log plant-MG-4883-n055, sha256 dc49e940e2; test no. 3006 Passed in gate 38, MG-1807 run 20261231T112840Z) Test a private mark set before the first and before the second request, for Claude and a local model, in tests/gui/test_mg4883_compose_asks_locks.cpp, and plant the fault per SC-006 (missing) 2026-12-30: the test is on main and passed in gate 22 (backlog.mg4883.ac06_private_mark, no. 2976, both rows: Claude and a local model). Open: the planted fault needs the owner's yes.
