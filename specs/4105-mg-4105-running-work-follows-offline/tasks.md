# Tasks: Running work follows a network change (MG-4105)

**Input**: specs/4105-mg-4105-running-work-follows-offline/ (spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md)
**Tests**: requested (scripted mocks; planted faults).

## Phase 1: Foundational

- [X] T001 [P] Add retireCase to tests/ai/budget/api_verb_route_check.cpp (retired refuses route.api.retired twice, 0 provider calls; retire during a send cancels it) (780203e282)
- [X] T002 [P] Write tests/gui/test_running_work_follows_offline.cpp: offlineEndsRun, equalSettingsKeepRun, noRunNothing (780203e282)

## Phase 2: User Story 1 - a running composer run ends when networking changes (P1)

- [X] T003 [US1] Add setNetworkKeySource and networkSettingsChanged to ComposerSessionService and the panel in src/gui/composer_session.h; record the key in chooseProvider and cancel on a differing key in src/gui/composer_session.cpp (780203e282)
- [X] T004 [US1] Wire the key source (networkSettingsKey of the Models panel) and ModelManager::providerChanged in src/gui/mainwindow.cpp (780203e282)

## Phase 3: User Story 2 - a dropped Claude API verb route never sends again (P1)

- [X] T005 [US2] Add ApiVerbRoute::retire()/retired() and the route.api.retired refusal (both checks) in include/midigenesis/ai/api_verb_route.h and src/ai/api_verb_route.cpp (780203e282)
- [X] T006 [US2] Retire instead of cancel in StudioAiConnection::networkSettingsChanged and buildVerbApiRoute, src/gui/ai_connection.cpp (780203e282)

## Phase 4: Polish

- [X] T007 Build mg_core_tests and mg_studio_tests (re-configure for the new test file) and run the quickstart regex; with scratchpad planted-faults-4105.patch, MG_PLANT_4105_RUN_KEPT fails offlineEndsRun and MG_PLANT_4105_RETIRE_IGNORED fails core.api_verb_route
- [X] T008 Fill plan Results in specs/4105-mg-4105-running-work-follows-offline/plan.md
- [X] T009 Run /speckit-converge and record its requirement-by-requirement table in specs/4105-mg-4105-running-work-follows-offline/tasks.md

## Requirement map (second run through the Skill tool)

| Requirement | Tasks |
|---|---|
| FR-001, SC-001 | T002 offlineEndsRun, T003, T004, T007 |
| FR-002, SC-002 | T002 equalSettingsKeepRun, T003 |
| FR-003, SC-003 | T001, T005, T006 |
| FR-004 | T001 (retire during a send), T005 (second check) |
| FR-005, SC-004 | T007 (both planted faults) |

## Dependencies

T001-T006 done; T007 build and run in slot-2b (allowed 2026-12-22 ~17:15 EST); T008 and T009 after T007.
T001 and T002 can run in parallel (different test programs).

## Converge result (2026-12-22, second run through the Skill tool)

| Requirement | Test | Result |
|---|---|---|
| FR-001, SC-001 | offlineEndsRun (ends, nothing resent, rows kept, Cancelled) | met |
| FR-002, SC-002 | equalSettingsKeepRun | met |
| FR-003, SC-003 | core.api_verb_route retireCase | met |
| FR-004 | retireCase (retire during a send) | met |
| FR-005, SC-004 | MG_PLANT_4105_RUN_KEPT, MG_PLANT_4105_RETIRE_IGNORED caught | met |

Converged: 0 findings.
