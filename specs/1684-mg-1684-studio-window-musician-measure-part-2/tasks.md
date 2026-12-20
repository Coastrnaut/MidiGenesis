# Tasks: Composer view next action matches the song (MG-1684)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/next-action.md](contracts/next-action.md)
**Tests**: requested (the ledger names `backlog.cap_0243.ac02_composer_next_action_matches_state`).

## Phase 1: Foundational

- [X] T001 Add `void songEmptied()` to `FirstSongFlow` in include/midigenesis/shell/simple.h and src/shell/simple.cpp: Created or Listened go to Ready when a brief is typed, else Empty, and clear the playback-unavailable note; every other state is unchanged
- [X] T002 [P] Add the transition checks (created -> emptied -> Ready; listened, no brief -> Empty; creating, failed, cancelled unchanged) to tests/core_standalone/shell_simple_check.cpp

## Phase 2: User Story 1 - the next action is one the song allows (P1)

**Independent test**: `backlog.cap_0243.ac02_composer_next_action_matches_state`.

- [X] T003 [US1] In src/gui/simple_compose_page.cpp, in a separate MG-1684 block on `StudioDocument::changed`, call `flow_.songEmptied()` when the composition has no notes, before `refresh()`
- [X] T004 [US1] Write tests/gui/test_composer_next_action.cpp: a window resized to its 1280 x 720 minimum; for empty, ready (long typed brief), created, listened and emptied-after-creation, the shown primary button equals the journey's next action, Listen, Open in Edit and Export MIDI are hidden for a song without notes, the brief text is unchanged, and `clipFindings(page)` is empty; prints each state, its action and the clip finding count
- [X] T005 [US1] Register `backlog.cap_0243.ac02_composer_next_action_matches_state` (offscreen, RESOURCE_LOCK qt-offscreen, timeout 300) in tests/qt/CMakeLists.txt

## Phase 3: Polish

- [X] T006 Build and run the new test, `gui.simple_mode` tests and the shell_simple core check

## Dependencies

T001 -> T002, T003 -> T004 -> T005 -> T006.
