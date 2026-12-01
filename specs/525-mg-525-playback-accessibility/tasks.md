# Tasks: MG-525 Playback accessibility

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/playback-accessibility-api.md, quickstart.md
**Tests**: required, written first. The red-phase log goes in `.autonomy/evidence/MG-525/`.

## Phase 1: Setup

- [X] T001 Register S608 (WCAG 2.2 Understanding 4.1.3) and S609 (QAccessible) in docs/research/sources.json, docs/research/source-register.md and docs/round3/research/research-review.md, and write docs/round3/research/mg-525-playback-accessibility.md.

## Phase 2: Tests first

- [X] T002 Write tests/gui/test_playback_accessibility.cpp and register it RUN_SERIAL in tests/CMakeLists.txt. It covers the bar oracle, play continuing across a step, an unloaded song loading paused, the status format and naming, focus stability with a mock clock, the announcement bound, the track name following the roll, and announce-once.
- [X] T003 Record the red-phase build in .autonomy/evidence/MG-525/red-phase-build.log.

## Phase 3: User Story 2 - accessible status (P1)

- [X] T004 [US2] Implement `TransportStatusLabel` in src/gui/transport_status.{h,cpp}. It shows the format "<State> · bar <b>, beat <n> of <total> · track <name>". It never takes focus (NoFocus), its description is "Transport status", and its text is its accessible name. It refreshes every 250 ms on a replaceable clock and counts its announcements.

## Phase 4: User Story 3 - no focus moves, throttled announcements (P1)

- [X] T005 [US3] Apply the announcement rule in src/gui/transport_status.cpp: announce only when the text changed, and only if the state changed or at least 1,000 ms have passed since the last announcement. Use QAccessible NameChanged only when accessibility is active, and count every announcement.

## Phase 5: User Story 1 - keyboard transport (P1)

- [X] T006 [US1] Add `returnToStart()`, `stepBar(int)`, `loadSongPaused()` and `announcePosition()` to src/gui/mainwindow.{h,cpp}. Add Transport actions `actionReturnToStart` (Ctrl+Home), `actionPreviousBar` ([), `actionNextBar` (]) and `actionAnnouncePosition` (Ctrl+Shift+Space). Put the status label on the status bar. A bar step while an audition holds the transport loads the song paused, taking the transport back for the song (analysis I1).

## Phase 6: User Story 4 - announce position (P2)

- [X] T007 [US4] Announce position sends exactly one announcement and a status-bar message without moving focus. It is tested in tests/gui/test_playback_accessibility.cpp.

## Phase 7: Polish

- [X] T008 Add four rows to docs/round3/ux/keyboard.md, add capability-map rows for the actions and `transportStatus`, and regenerate the UX inventory.
- [X] T009 Run the Release build with `-j 16`, then the targeted ctest (playback accessibility, keyboard map, naming, focus traversal, studio, the MIDI and export suites, and ux/governance/docs). Run the core-only build and ctest. Save the logs and a README to .autonomy/evidence/MG-525/.

**Optional owner validation**: use NVDA or Narrator to check what is spoken. The agent does not perform this check and does not claim its result.

## Dependencies

T001 → T002/T003 → US2 → US3 → US1 → US4 → Polish.

## Phase 8: Convergence

- [X] T010 Test that the status names the owner (instrument preview) while a key audition holds the transport, in tests/gui/test_playback_accessibility.cpp per Spec Edge Cases (partial)
