# Tasks: Offline switch stops sending (MG-4071)

**Input**: specs/4071-mg-4071-offline-switch-stops-sending/ (spec.md, plan.md, research.md, data-model.md, contracts/route-key.md)
**Tests**: requested (test first; failing run on the unfixed code kept).

## Phase 1: Setup

- [X] T001 Add `QString networkSettingsKey(const qt::NetworkSettings&)` ("mode,a:<host>:<port>...,l:<host>:<port>..." in stored order) declared in src/gui/ai_connection.h and defined in src/gui/ai_connection.cpp, not yet used by build() (678b131ad6)

## Phase 2: Foundational (tests first)

- [X] T002 Write tests/gui/test_offline_switch_stops_sending.cpp with cases offlineFromModelsPanel, offlineWrittenElsewhere, runningRequestCancelled, hostAndLanServerRemoved and routeKeyHasNetwork (planted faults: settings left out of the key; only the mode in the key), planted loopback server only, in-memory key store with no key (678b131ad6)
- [x] T003 Build mg_studio_tests on the unfixed build() and run `test_offline_switch_stops_sending`; keep the failing log as C:/GIT/MidiGenesis-tmp/spec-evidence-1223/MG-4071/before-fix.txt (the four studio cases are expected to fail) (the same log, line ends aside, is C:/GIT/MidiGenesis-tmp/spec6-logs/mg4071/before-fix.log: the four cases fail; it does not name the commit it was built from)

## Phase 3: User Story 1 - Choosing Offline stops the next request (P1)

**Independent test**: offlineFromModelsPanel and offlineWrittenElsewhere.

- [X] T004 [US1] In `StudioAiConnection::build()` (src/gui/ai_connection.cpp) read the stored network settings before the key and append `networkSettingsKey(net)` to the route key (FR-001) (36f24c043f; src/gui/ai_connection.cpp:261-271)
- [X] T005 [US1] Add slot `networkSettingsChanged()` and member `netKey_` in src/gui/ai_connection.h; in src/gui/ai_connection.cpp compare the stored key with `netKey_`, and only when it differs record it and call `configurationChanged()` (FR-002, FR-004); connect `ModelManager::providerChanged` to it in `installStudioAiConnection`, and set `netKey_` there (36f24c043f; done with one key per kept chain, `chainNetKey_` and `verbChainNetKey_` at ai_connection.h:169, 174, set ai_connection.cpp:317, 323, instead of one `netKey_`; slot ai_connection.cpp:559-577, connected :880)

## Phase 4: User Story 2 - A running request is cancelled (P1)

**Independent test**: runningRequestCancelled.

- [X] T006 [US2] In `networkSettingsChanged()` cancel `chain_`, `verbChain_` and `verbApiRoute_` before `configurationChanged()` drops them (FR-003); nothing is resent (36f24c043f; ai_connection.cpp:564-575)

## Phase 5: User Story 3 - Removing a host or LAN server drops the kept provider (P2)

**Independent test**: hostAndLanServerRemoved.

- [X] T007 [US3] Record `verbApiNetKey_` when `buildVerbApiRoute()` creates a session; `verbApiRoute()` returns null and `buildVerbApiRoute()` replaces (cancelling) a session built with another network key (FR-005), in src/gui/ai_connection.h/.cpp (36f24c043f; ai_connection.cpp:894-903, 925)

## Phase 6: Polish

- [X] T008 Add the core-step row for `test_offline_switch_stops_sending` in tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops it (no row needed: the test is a Qt test, not in the Qt-free core inventory; core.gate_core_step_dropped_list core and release modes OK in batch P)
- [X] T009 Build mg_studio_tests, run `^test_offline_switch_stops_sending$` and the neighbouring GUI suites `^(test_ai_connection_e2e|test_declined_consent_offline|test_declined_offer_reopen|test_provider_panel|backlog\.r8_301\..*)$`; keep the passing log as C:/GIT/MidiGenesis-tmp/batch-p-logs/after-4071.log (C:/GIT/MidiGenesis-tmp/batch-p-logs/after-4071.log: 8 of 8)
- [X] T010 Fill plan Results in specs/4071-mg-4071-offline-switch-stops-sending/plan.md (counts, both logs, named places for registration)

## Dependencies

T001-T002 done; T003 before T004; T004-T007 in src/gui/ai_connection.* run in order; T008 parallel with T004-T007; T009 after T007; T010 last.
MVP: US1 (T004-T005). No parallel tasks inside the one source file.
