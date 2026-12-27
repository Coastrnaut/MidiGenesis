# Tasks: "Local only" stops Claude Code (MG-4279)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/refusal.md, quickstart.md
**Tests**: requested (FR-007); each is committed before the code it checks. A box is ticked only with a log that proves it.

## Phase 1: Setup

- [X] T001 Register test_local_only_stops_claude_code in tests/qt/CMakeLists.txt beside test_offline_stops_claude_code

## Phase 2: Foundational

- [X] T002 `NetworkHold` and the reason kept by `OfflineWatch` in include/midigenesis/qt/offline_watch.h

## Phase 3: User Story 1 - Nothing starts while "Local only" is chosen (P1)

**Independent test**: with "Local only" stored each route is used once; the stand-in's start count stays 0.

- [X] T003 [US1] Tests refusesEveryRoute (with the change to Offline), sendOfEarlierPreviewRefused, runPageRefused, askStepPaused,
  laterSongRefused and localOnlyJustBeforeStart in tests/gui/test_local_only_stops_claude_code.cpp per FR-001, FR-002
- [X] T004 [US1] The check answers "Local only" in src/gui/ai_connection_wiring.cpp; code and words in `offlineRefusal`,
  src/qt/cli_studio_route.cpp per FR-001, FR-002
- [X] T005 [US1] Batch rules for `net.local_only` in src/ai/factory/factory_run.cpp and factory_cells.cpp, with cases in
  tests/core_standalone/factory_run_check.cpp; the paused Ask step in src/gui/factory_ask_view.cpp per FR-001, FR-003

## Phase 4: User Story 2 - Choosing "Local only" stops what is running (P1)

**Independent test**: the stand-in hangs; the program ends long before its limit when "Local only" is stored.

- [X] T006 [US2] Tests runningSendStopped, runningCompleteAnswerKept, runningSongStopped and runningUsageReadingStopped in
  tests/gui/test_local_only_stops_claude_code.cpp per FR-003
- [X] T007 [US2] `offlineStopped` and `stopForOffline` take the reason in src/qt/cli_studio_route.cpp, factory_cli_route.cpp and
  src/gui/ai_connection.cpp; the words in src/gui/cli_send_preview.cpp per FR-003

## Phase 5: User Story 3 - Nobody else is cut off (P1)

**Independent test**: with no stored mode and with "Approved remote" a send can be prepared.

- [X] T008 [US3] Test othersWorkAsBefore in tests/gui/test_local_only_stops_claude_code.cpp per FR-004
- [X] T009 [US3] Tests that stored "Local only" only to have networking on store "Approved remote" instead:
  tests/gui/test_offline_stops_claude_code.cpp, tests/gui/test_unchosen_network_mode.cpp per FR-004

## Phase 6: User Story 4 - Nobody is surprised or stuck (P1)

**Independent test**: the question about a model on this computer is read and answered; the button of each refusal is pressed. All of
it is written and not built.

- [X] T013 [US4] Tests saysThatItSetsLocalOnly, claudeCodeUsersAsked, eachAnswerStored, otherModesKept and turnedOnWhileOpen in
  tests/gui/test_local_offer_asks_first.cpp per FR-008, SC-006
- [X] T014 [US4] `localOfferMode` and `useLocalOffer` (stores no mode without an answer that named it), the words and the second answer
  of the question in src/gui/ai_connection.h and src/gui/ai_connection.cpp per FR-008
- [X] T015 [US4] Test refusalLeadsToSetting (six places) in tests/gui/test_local_only_stops_claude_code.cpp per FR-009, SC-007
- [X] T016 [US4] The button in src/gui/network_mode_link.h and src/gui/network_mode_link.cpp, used by src/gui/cli_send_preview.cpp,
  factory_ask_view.cpp, factory_run_page.cpp, ai_verb_panel.cpp, cli_route_settings_panel.cpp and ai_song_flow.cpp; its rows in
  tools/repo_check/data/ux/capability-map.md per FR-009
- [X] T017 [US4] The question and the button in docs/guides/ai-composer.md per FR-006, FR-008, FR-009 (done: docs/guides/ai-composer.md:24-28; judged right by reader EE, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 17 (not said: Claude Code turned off while a song of it runs gives the same warning))
- [X] T018 [US4] Red run of T013 and T015 with MG_PLANT_4279_MODE_NOT_ASKED and MG_PLANT_4279_NO_BUTTON
  (C:/GIT/MidiGenesis-tmp/spec-handover/planted-4227-and-4279.patch); log into C:/GIT/MidiGenesis-tmp/spec-evidence-1223/MG-4279/ per SC-006, SC-007

## Phase 7: Polish

- [X] T010 [P] The sentence on "Local only" in docs/guides/ai-composer.md and the tooltip in src/gui/panels.cpp per FR-006 (done: docs/guides/ai-composer.md:20-23 and :1215-1216, tooltip src/gui/panels.cpp:564-566; judged right by reader EE, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 17)
- [X] T011 Build, run the tests of quickstart.md green, with the command line's own cli.factory_cli_route and cli.factory_auto_usage (FR-005);
  logs into C:/GIT/MidiGenesis-tmp/spec-evidence-1223/MG-4279/ per SC-001 to SC-004
- [X] T012 Red run with C:/GIT/MidiGenesis-tmp/spec-handover/planted-4279.patch (MG_PLANT_4279_OFFLINE_ONLY: the check looks at Offline
  only); log into C:/GIT/MidiGenesis-tmp/spec-evidence-1223/MG-4279/ per SC-005

## Dependencies

T001 and T002 first; T003 before T004 and T005; T006 before T007; T009 with T004 (the old setups fail once the check knows "Local only");
T011, T012 and T018 last. Stories 1 to 3 share the one check, so they are delivered together. T013 before T014, T015 before T016. MVP:
Phase 3. Parallel: T010, and T013 beside T015.

## Phase 8: Convergence

- [X] T019 Build and run turnedOffSongNamed in tests/gui/test_local_only_stops_claude_code.cpp (Claude Code turned off while its song runs: the
  question names the song, Enter does not agree, the song ends with the answer) per FR-008, SC-006 (partial)
- [X] T020 Build and run the "song" case of refusalLeadsToSetting (the song flow, the sixth place) per FR-009, SC-007 (partial)
- [X] T021 Red run of T019 with C:/GIT/MidiGenesis-tmp/spec-handover/planted-4279-turned-off-song-not-named.patch per FR-007 (missing)
