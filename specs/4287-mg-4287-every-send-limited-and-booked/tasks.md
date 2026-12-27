# Tasks: Every request follows the person's limits and is entered in the song's cost record, or the cost view says that it is not

**Input**: Design documents from `/specs/4287-mg-4287-every-send-limited-and-booked/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/limits-and-record.md, quickstart.md; the test window of
MG-4286 (tests/support/studio_accounts.h)

**Tests**: required (FR-009): red first, in a commit of their own without the fix, through the studio window, invented keys, MOCK only.

**Boxes**: a box is ticked only from a build or test log. Nothing is built before the lead's go.

## Phase 1: Setup

- [X] T001 Register the named tests `backlog.mg_4287.*` in tests/qt/CMakeLists.txt after the MG-4286 block

## Phase 2: Foundational

- [X] T002 A way to make the song's cost record refuse new entries (a trigger in the test database) in tests/support/studio_accounts.h
- [X] T003 The part of `applySpendSafety` that adds the song's record becomes a function of its own, and the window hands it to the Models
  panel and the Provider studio, in src/gui/mainwindow.h, src/gui/mainwindow.cpp, src/gui/panels.h and src/gui/provider_studio.h

## Phase 3: User Story 1 - My limit holds over all runs of the Composer session (P1)

**Goal**: one count per way from the opening of the window.

**Independent Test**: `ctest -R "^backlog\.mg_4287\.(session|no_limit)"`

- [X] T004 [US1] Red tests `session_limit_over_runs` (Claude and local model; two runs, then the limit raised by one, then the other way
  with its own count) and `session_cancelled_run_counts`, and the control `no_limit_runs_both`, in
  tests/gui/test_mg4287_every_send_booked.cpp
- [X] T005 [US1] A kept count per way; a run starts from it and stores it back when the session lets go of its provider, in
  src/gui/mainwindow.h and src/gui/mainwindow.cpp

## Phase 4: User Story 2 - The status check is entered in the song's cost record (P1)

**Goal**: an entry before sending, completed afterwards; nothing is sent without it.

**Independent Test**: `ctest -R "^backlog\.mg_4287\.status"`

- [X] T006 [US2] Red tests `status_check_entered` and `status_check_unwritable` in tests/gui/test_mg4287_every_send_booked.cpp
- [X] T007 [US2] The status check adds the entry with the role `status_check` and says when it cannot be written, in
  src/gui/provider_studio.cpp

## Phase 5: User Story 3 - The connection test follows my limits too (P2)

**Goal**: limits over all tests, an entry before sending, and honest words when nothing was sent.

**Independent Test**: `ctest -R "^backlog\.mg_4287\.(connection|no_song)"`

- [X] T008 [US3] Red tests `connection_test_limited` (also: a cost limit and no price), `connection_test_entered`, `connection_test_unwritable` and the control
  `no_song_no_entry` in tests/gui/test_mg4287_every_send_booked.cpp
- [X] T009 [US3] The connection test takes the limits, a kept count and the entry with the role `connection_test`; "Not contacted" when
  nothing was sent, in src/gui/panels.h and src/gui/panels.cpp

## Phase 6: User Story 4 - The cost view says what it does not include (P2)

**Goal**: one sentence about batches.

**Independent Test**: `ctest -R "^backlog\.mg_4287\.cost_view"`

- [X] T010 [US4] Red test `cost_view_names_batches` (also: a sent batch adds no entry) in tests/gui/test_mg4287_every_send_booked.cpp
- [X] T011 [US4] The sentence in the note of src/gui/cost_token_panel.cpp

## Phase 7: Polish

- [X] T012 Planted faults as patches in C:/GIT/MidiGenesis-tmp/spec-handover: planted-4287-session-counts-anew.patch,
  planted-4287-check-not-entered.patch, planted-4287-test-unlimited.patch; each makes its tests in quickstart.md fail
- [ ] T013 Red on the commit "MG-4287 tests only": every `backlog.mg_4287.*` test but `no_limit_runs_both` and `no_song_no_entry` fails
- [x] T014 Green on the fix: `^backlog\.mg_(428[01367])\.` and the neighbours listed in quickstart.md

## Dependencies

T001 and T002 come first; T003 before T007 and T009. The stories are independent of each other after them. Red tests of a story before
its code. T013 before T014. No task is marked parallel: the stories share one test file.

## Implementation Strategy

Stories 1 and 2 cover the paid requests and are the smallest delivery. Stories 3 and 4 follow in the same change.

## Phase 8: Convergence

- [X] T015 Test `session_count_goes_on_in_song`: a song is opened after a run without one; the count goes on and the next request is
  entered in that song, in tests/gui/test_mg4287_every_send_booked.cpp per FR-001 and Edge Cases (partial)
- [X] T016 `status_check_entered` also shows that a check approved above a limit is entered, in
  tests/gui/test_mg4287_every_send_booked.cpp per FR-002 and Edge Cases (partial)
- [ ] T017 The red log of the tests-only commit 28b475cefe is kept and T013 is ticked from it (FR-009)
- [x] T018 (t2.log: all five passed) FR-008: the tests that hold the Claude Code routes unchanged are named and green on this tip: `test_claude_cli_provider`,
  `test_claude_cli_preflight`, `test_claude_cli_flags`, `test_claude_cli_studio_route`, `test_claude_cli_studio_entry`
- [x] T019 (t2.log and t3.log: every neighbour passed; test_spend_safety is registered as two gui.r6_* tests, quickstart.md corrected) SC-006: the neighbours of quickstart.md green on this tip
- [x] T020 converge.md's FR-005 row names src/gui/panels.cpp:1053-1056 (ticked 2026-12-26: converge.md:50 names src/gui/panels.cpp:1053-1056 and the words are there; confirmed by the outside closeout read of 2026-12-26, section B)
