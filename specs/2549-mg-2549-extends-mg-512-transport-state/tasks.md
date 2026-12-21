# Tasks: Release-tail stop at the documented point (MG-2549)

**Input**: design documents in `specs/2549-mg-2549-extends-mg-512-transport-state/`
**Tests**: requested by the ledger (backlog.r8_276.ac01).

## Phase 1: Setup

- [X] T001 Re-run `cmake --preset windows-msvc-ninja` after adding the new test file (glob) and the alias in tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Add `contentEnd` to `TransportSnapshot`, `releaseTail` to `TransportEvent` and the `contentEndSeconds` argument to `TransportState::claim` in include/midigenesis/core/transport.h ("equals duration when the claimer gives none (negative or non-finite); clamped to [0, duration]", data-model.md)
- [X] T003 Implement them in src/core/transport.cpp: `log` sets `releaseTail = position > contentEnd`; claim stores the clamped content end

## Phase 3: User Story 1 - Audition during the release tail (P1) MVP

**Goal**: the song stops at the player's real position; the log records the cut point and the tail mark.
**Independent test**: backlog.r8_276.ac01.

- [X] T004 [US1] In src/qt/transport.cpp `claimAndLoad`, sync the state from the player (`state_.sync(player_->position(), player_->isPlaying())`) before `player_->stop()` when another owner holds the transport, and pass the content end of `c`
- [X] T005 [US1] Add `double contentEndSeconds(const Composition&)` (audible tracks as `hasAudibleNotes`, tempo map seconds) to include/midigenesis/qt/transport.h and src/qt/transport.cpp
- [X] T006 [P] [US1] Write tests/qt/test_transport_release_tail.cpp: song claimed, played from inside its tail, advanced by reading samples from the player's source, then the instrument preview claims: preempted position = player position (<= 1 frame), releaseTail true; owner preview at 0; before-tail switch not marked; paused-in-tail switch marked; candidate audition same rule; reclaim logs nothing
- [X] T007 [US1] Register `backlog.r8_276.ac01` (mg_qt_tests test_transport_release_tail tailCutAtPlayerPosition) in tests/qt/CMakeLists.txt

## Phase 4: User Story 2 - The documented point (P2)

- [X] T008 [US2] Add the stop rule to the Transport section of docs/guides/professional.md (both transport paragraphs carry the Space note; add after "Tested by `test_global_transport`...")

## Phase 5: Polish

- [X] T009 Build `mg_qt_tests` through the build token; run `ctest -R "^(backlog\.r8_276\.ac01|test_transport_release_tail|test_transport_state|test_transport_service|test_transport_cache|gui\.transport\.)"` through the test token, plus `core.shell_transport` and the core transport standalone check if registered

## Dependencies

T002 -> T003 -> T004/T005 -> T006 -> T007 -> T009; T008 independent.

## Parallel examples

T006 and T008 beside T004/T005.

## Implementation strategy

MVP = US1; US2 is one paragraph.
