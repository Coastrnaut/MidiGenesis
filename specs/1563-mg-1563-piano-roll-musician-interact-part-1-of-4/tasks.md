# Tasks: MG-1563 Proposal bar keys, ghost double-click, key audition while busy

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/keys-and-status.md](contracts/keys-and-status.md), [quickstart.md](quickstart.md)
**State**: spec ahead; every box stays open until built and run in a shared round. Tests first. Plants live in the tests only.
**Regex**: `^backlog\.cap_0196\.ac0[124]_`

## Phase 1: Setup

- [ ] T001 In tests/qt/CMakeLists.txt (next to the pattern at lines 609-611: offscreen, PATH, QT_PLUGIN_PATH, TIMEOUT 300) register backlog.cap_0196.ac01_proposal_bar_keyboard_activation `COMMAND mg_studio_tests test_mg1563_proposal_keys`, backlog.cap_0196.ac02_double_click_ghost_activates_track `COMMAND mg_studio_tests test_mg1563_ghost_activate`, backlog.cap_0196.ac04_key_audition_while_busy `COMMAND mg_studio_tests test_mg1563_key_voice`

## Part A

### Phase 2: User Story 1 - Accept or discard a proposal without the mouse (P1)

- [ ] T002 [P] [US1] Write tests/gui/test_mg1563_proposal_keys.cpp: through a real MainWindow make a selection proposal, focus the roll, send Alt+Shift+A: proposal accepted, status line "Proposal accepted", revision +1; new proposal, Alt+Shift+D: discarded, status line "Proposal discarded; the song is unchanged", revision unchanged; no proposal: both keys change nothing and the status line names the missing proposal; Space on a focused bar button acts as a click; the buttons' tooltips name the keys; plant: a test-local window copy with the two actions removed fails the first case (scenario 5)
- [ ] T003 [US1] In src/gui/mainwindow.cpp add the two actions (Alt+Shift+A "Accept proposal", Alt+Shift+D "Discard proposal", window shortcut context), move the button lambdas into two shared member functions used by buttons and actions, add tooltips; discard with no proposal reports it in the status line
- [ ] T004 [P] [US1] In src/gui/shortcut_help.cpp add the two rows; run tests/gui/test_keyboard_action_map.cpp (MG-527 conflicts) unchanged

### Phase 3: User Story 2 - Double-click a ghost note to work on its track (P1)

- [ ] T005 [P] [US2] Write tests/gui/test_mg1563_ghost_activate.cpp through a real MainWindow's roll (the user's way; the song revision is the window document's) with tracks A (active) and B: double-click a B note: activeTrackChanged(B), modeText names B, song revision and note count unchanged; next draw-mode click adds on B; B locked / hidden: A stays active and the contract status lines appear; empty-space double-click: nothing; plant: a test subclass whose press path adds a note in draw mode on a ghost note fails on the note count
- [ ] T006 [US2] In src/gui/pianoroll_raster.cpp `mouseDoubleClickEvent` (444-454): plain left double-click, `topDrawnNoteAt` over non-active drawn notes, activate through the `switchActiveTrack` path (pianoroll_raster.h:268-270); locked or hidden gives the status line; in the draw-mode press path skip adding when a ghost note is under the pointer

## Part B

### Phase 4: User Story 3 - Hear a key while the song plays or renders (P2)

- [ ] T007 [P] [US3] Write tests/gui/test_mg1563_key_voice.cpp: presses go through the main window's KeyAuditionStrip (mouse press and release on a key row, the user's way); a test audio sink pulls `PcmSource` buffers; "render pending" = a song claimAndLoad whose test synth backend holds the render open until the test releases it; playing song + key press: next buffer holds the key sound (difference from the song-only buffer) and the song position keeps advancing; render pending + press: next buffer holds it; release, focus loss, Escape, hide: next buffer has no key sound; song stops while held: key keeps sounding until release; plant: a test-local auditioner that calls `claimAndLoad` (today's path) fails the "song keeps playing" case
- [ ] T008 [US3] In include/midigenesis/qt/playback.h and src/qt/playback.cpp add the key voice to `PcmSource::readData` (adds to song PCM or silence; starts the sink when idle) with a short release fade
- [ ] T009 [US3] Add the per-instrument key-sample cache (data-model.md: "per instrument (program, channel, source) a map pitch -> short PCM sample; filled in the background, cleared when the instrument changes") and nearest-pitch resampling until a pitch is cached (open point R4 for the lead)
- [ ] T010 [US3] In src/gui/key_audition.cpp/.h route `KeyAuditioner::press/release/cancel` to the voice instead of `claimAndLoad`; keep every stop path and the 4-second cap; run tests/gui/test_key_audition.cpp and test_layered_roll_audition_bridge.cpp unchanged

## Phase 5: Polish

- [ ] T011 After the shared build: run the regex and the unchanged tests named in SC-002; record counts and plant lines in this file
- [ ] T012 Converge: table of FR-001..FR-004, SC-001, SC-002 and AC-1/2/4 to code line and assertion, by hand

## Dependencies

T001 first; part A (T002-T006) and part B (T007-T010) are independent and may be split into two ids by the lead. Within each story the test comes first. T011-T012 last.
