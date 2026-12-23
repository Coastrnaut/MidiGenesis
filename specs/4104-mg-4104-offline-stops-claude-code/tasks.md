# Tasks: Offline stops Claude Code (MG-4104)

**Input**: specs/4104-mg-4104-offline-stops-claude-code/ (spec.md, plan.md, research.md, data-model.md, contracts/offline-refusal.md)
**Tests**: requested (stand-in program only; planted fault).

## Phase 1: Setup

- [X] T001 Add `offlineRefusal()`, `setOfflineCheck`, `offlineCheck`, `offlineChosen` in include/midigenesis/qt/cli_studio_route.h and src/qt/cli_studio_route.cpp ("net.offline"; message names Models > Network mode, Local only or Approved remote) (d0405f8a6c)

## Phase 2: Foundational

- [X] T002 Write tests/gui/test_offline_stops_claude_code.cpp (refusesBeforePreview, runningProgramEnded, noStoredModeOldRoute, plantedModeNotRead) and add it to the stand-in definitions in tests/qt/CMakeLists.txt (d0405f8a6c)

## Phase 3: User Story 1 - Offline stops Claude Code before anything is shown or started (P1)

- [X] T003 [US1] Call `offlineRefusal(offline_)` first in `CliStudioRoute::prepare()` and before any start in `CliStudioRoute::send()` in src/qt/cli_studio_route.cpp (d0405f8a6c)
- [X] T004 [US1] Set the check in `AiConnectionWiring::cliRoute()` (src/gui/ai_connection_wiring.cpp): "true when the key is present and loads as Offline" (d0405f8a6c)
- [X] T005 [US1] Refuse in the factory arm and resolver (src/gui/factory_ask_view.cpp) and the shell's factory resolver (src/gui/studio_shell.cpp) (d0405f8a6c)

## Phase 4: User Story 2 - A running Claude Code program is ended (P1)

- [X] T006 [US2] Connect `ModelManager::providerChanged` to `CliStudioRoute::cancel()` while `offlineChosen()` in `installStudioAiConnection` (src/gui/ai_connection.cpp) (d0405f8a6c)

## Phase 5: User Story 3 - No stored mode keeps the old route (P2)

- [X] T007 [US3] The check answers false when `network/mode` is absent (src/gui/ai_connection_wiring.cpp) (d0405f8a6c)

- [X] T011 [US3] Connect `QComboBox::activated` to `setNetworkMode` in src/gui/panels.cpp so the shown entry is stored when picked (FR-009); assert in `noStoredModeOldRoute` of tests/gui/test_offline_stops_claude_code.cpp that picking the shown Offline entry makes prepare refuse net.offline (SC-005)

## Phase 6: Polish

- [X] T008 Merge the tested MG-4071 tip into fix/mg-4104-offline-claude-code (both touch `installStudioAiConnection` in src/gui/ai_connection.cpp; keep both hooks)
- [X] T009 Build mg_studio_tests and run `^(test_offline_stops_claude_code|test_cli_send_preview|test_factory_ask|test_proof_d_cases|test_offline_switch_stops_sending)$`; keep the log as specs/4104-mg-4104-offline-stops-claude-code/evidence/after.log
- [X] T010 Fill plan Results in specs/4104-mg-4104-offline-stops-claude-code/plan.md

## Dependencies

T001-T007 done in one commit; T008 after MG-4071 is tested; T009 after T008; T010 last.
