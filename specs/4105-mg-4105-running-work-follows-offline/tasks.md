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

- [ ] T007 Build mg_core_tests and mg_studio_tests (re-configure for the new test file) and run the quickstart regex; with scratchpad planted-faults-4105.patch, MG_PLANT_4105_RUN_KEPT fails offlineEndsRun and MG_PLANT_4105_RETIRE_IGNORED fails core.api_verb_route
- [ ] T008 Fill plan Results in specs/4105-mg-4105-running-work-follows-offline/plan.md

## Dependencies

T001-T006 done by reading only; T007 when builds are allowed again; T008 last.
