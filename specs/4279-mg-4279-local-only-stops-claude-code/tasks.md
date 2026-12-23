# Tasks: "Local only" stops Claude Code (MG-4279)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/refusal.md, quickstart.md
**Tests**: requested (FR-007); each is committed before the code it checks. A box is ticked only with a log that proves it.

## Phase 1: Setup

- [ ] T001 Register test_local_only_stops_claude_code in tests/qt/CMakeLists.txt beside test_offline_stops_claude_code

## Phase 2: Foundational

- [ ] T002 `NetworkHold` and the reason kept by `OfflineWatch` in include/midigenesis/qt/offline_watch.h

## Phase 3: User Story 1 - Nothing starts while "Local only" is chosen (P1)

**Independent test**: with "Local only" stored each route is used once; the stand-in's start count stays 0.

- [ ] T003 [US1] Tests refusesEveryRoute (with the change to Offline), sendOfEarlierPreviewRefused, runPageRefused, askStepPaused,
  laterSongRefused and localOnlyJustBeforeStart in tests/gui/test_local_only_stops_claude_code.cpp per FR-001, FR-002
- [ ] T004 [US1] The check answers "Local only" in src/gui/ai_connection_wiring.cpp; code and words in `offlineRefusal`,
  src/qt/cli_studio_route.cpp per FR-001, FR-002
- [ ] T005 [US1] Batch rules for `net.local_only` in src/ai/factory/factory_run.cpp and factory_cells.cpp, with cases in
  tests/core_standalone/factory_run_check.cpp; the paused Ask step in src/gui/factory_ask_view.cpp per FR-001, FR-003

## Phase 4: User Story 2 - Choosing "Local only" stops what is running (P1)

**Independent test**: the stand-in hangs; the program ends long before its limit when "Local only" is stored.

- [ ] T006 [US2] Tests runningSendStopped, runningCompleteAnswerKept, runningSongStopped and runningUsageReadingStopped in
  tests/gui/test_local_only_stops_claude_code.cpp per FR-003
- [ ] T007 [US2] `offlineStopped` and `stopForOffline` take the reason in src/qt/cli_studio_route.cpp, factory_cli_route.cpp and
  src/gui/ai_connection.cpp; the words in src/gui/cli_send_preview.cpp per FR-003

## Phase 5: User Story 3 - Nobody else is cut off (P1)

**Independent test**: with no stored mode and with "Approved remote" a send can be prepared.

- [ ] T008 [US3] Test othersWorkAsBefore in tests/gui/test_local_only_stops_claude_code.cpp per FR-004
- [ ] T009 [US3] Tests that stored "Local only" only to have networking on store "Approved remote" instead:
  tests/gui/test_offline_stops_claude_code.cpp, tests/gui/test_unchosen_network_mode.cpp per FR-004

## Phase 6: Polish

- [ ] T010 [P] The sentence on "Local only" in docs/guides/ai-composer.md and the tooltip in src/gui/panels.cpp per FR-006
- [ ] T011 Build, run the tests of quickstart.md green, with the command line's own cli.factory_cli_route and cli.factory_auto_usage (FR-005);
  logs into evidence/ per SC-001 to SC-004
- [ ] T012 Red run with C:/GIT/MidiGenesis-tmp/spec-handover/planted-4279.patch (MG_PLANT_4279_OFFLINE_ONLY: the check looks at Offline
  only); log into evidence/ per SC-005

## Dependencies

T001 and T002 first; T003 before T004 and T005; T006 before T007; T009 with T004 (the old setups fail once the check knows "Local only");
T011 and T012 last. The three stories share the one check, so they are delivered together. MVP: Phase 3. Parallel: T010.
