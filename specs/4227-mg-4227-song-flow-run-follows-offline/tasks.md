# Tasks: Running studio work follows Offline (MG-4227)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/offline-stops-running-work.md, quickstart.md
**Tests**: requested (red first, then the fix); boxes for runs stay open until the run happened.

## Phase 1: Setup

- [x] T001 Confirm the layer-1 base: `fix/mg-4105-running-work-offline` holds MG-4104's fix 22930a03d1 (`git log` in the slot)

## Phase 2: User Story 1 - Offline ends a run with a handed-in provider (P1) 🎯 MVP

**Independent test**: a holding mock handed to the window's composer session as the song flow does; Offline in the Models panel.

- [x] T002 [US1] Red test `offlineEndsHandedInRun` in tests/gui/test_running_work_follows_offline.cpp: start through
  `ComposerSessionService::startFromPlanText(plan, params, mock)` with `useProvider`, choose Offline, expect the run to end within
  10 s, no further request, proposals kept, status "Offline stopped the run; the results that arrived are kept."
- [x] T003 [US1] Tests `equalSettingsKeepHandedInRun` and `otherChangeEndsHandedInRun` (an allowlist host removed: "The network
  settings changed while the run was going.") in tests/gui/test_running_work_follows_offline.cpp
- [x] T004 [US1] Note the network key on the handed-in branch of `ComposerSessionService::chooseProvider` in
  src/gui/composer_session.cpp (committed); the planted switches `MG_PLANT_4227_OVERRIDE_OPEN` and `MG_PLANT_4227_BEFORE_FIX`
  exist only in the slot's uncommitted planted patch
- [x] T005 [US1] Add `setOfflineSource` to src/gui/composer_session.h (service and panel) and the Offline wording in
  `networkSettingsChanged()` in src/gui/composer_session.cpp; wire it in src/gui/mainwindow.cpp from the Models panel's stored mode

## Phase 3: User Story 3 - Offline stops a studio factory run before its next send (P1)

**Independent test**: the Factory tab's route made online through the studio, then Offline, then a send; the stand-in counted.

- [x] T006 [US3] Red test `factoryRouteSendRefusedOffline` in tests/gui/test_offline_stops_claude_code.cpp: resolve the Ask
  view's route online (FactoryAskView::envFor), choose Offline, send one planned request through the route's sender, expect
  net.offline and no line in the FAKE_CLAUDE_COUNT file
- [x] T007 [US3] Add `std::function<bool()> offline` to `FactoryCliRouteFacts` in include/midigenesis/qt/factory_cli_route.h and
  refuse `net.offline` (policy refused) at the start of `CliSender::send` in src/qt/factory_cli_route.cpp
- [x] T008 [US3] Pass the studio route's `offlineCheck()` in both studio resolvers: src/gui/studio_shell.cpp (Run page) and
  src/gui/factory_ask_view.cpp (Ask view); src/cli_ws/factory_host.cpp unchanged

## Phase 4: User Story 2 - Every studio provider asks the current settings (P1, branch `fix/mg-4227-layer2`)

**Independent test**: a chain built online, Offline written to the settings file with no signal, the next send refused, 0 calls.

- [X] T009 [US2] Cut `fix/mg-4227-layer2` from batch Q (2545c2dbc6) with layer 1 and the three MG-2335 commits, this spec folder included (done: fix/mg-4227-layer2 was cut and contains batch Q 2545c2dbc6 (git merge-base --is-ancestor 2545c2dbc6 e12cc49690); its content is in this branch and its logs in C:/GIT/MidiGenesis-tmp/spec-evidence-1223/MG-4227/)
- [X] T010 [US2] Red test `heldChainRefusedAfterOffline` (and `heldChainSendsWhenUnchanged`) in the new file
  tests/gui/test_studio_chain_live_network.cpp (that branch has no test_verb_api_route_follows_limits.cpp)
- [X] T011 [US2] Set `ProviderChainOptions::liveNetwork` from the stored settings at every studio chain build: src/gui/ai_connection.cpp
  (route), src/gui/mainwindow.cpp (composer supplier, composeWithProvider, composeWithLocalLlm), src/gui/panels.cpp
  (testConnection), src/gui/provider_studio.cpp (the check)

## Phase 5: Runs (after the build; open until run)

- [x] T012 Build mg_studio_tests and mg_core_tests in slot-2b through the build token (-j 5, targets only)
- [x] T013 Red run: the new US1 and US3 cases fail with the fix undone (planted `MG_PLANT_4227_BEFORE_FIX`); log kept
- [x] T014 Green run of `^(test_running_work_follows_offline|test_offline_stops_claude_code|test_verb_api_route_follows_limits)$`
- [x] T015 Planted run: `MG_PLANT_4227_OVERRIDE_OPEN=1` makes `offlineEndsHandedInRun` fail (SC-006)
- [X] T016 Layer 2 build and run on its branch once MG-2335 is merged

## Phase 6: Polish

- [X] T017 Converge table (each FR and SC with the file and line or the test, or the gap) in the converge step (done: the table is converge.md of this folder)

## Dependencies

- T002-T005 and T006-T008 touch disjoint files and are independent of each other; T009-T011 wait for MG-2335.
- Runs T012-T015 need T002-T008; T016 needs T009-T011.

## Parallel example

- T002/T003 (tests/gui/test_running_work_follows_offline.cpp) beside T006 (tests/gui/test_offline_stops_claude_code.cpp).

## Implementation strategy

MVP is User Story 1 (the song flow's run). User Story 3 lands in the same commit series; User Story 2 follows on its own branch.
MG-4227 is recorded only when both layers are gated.

## Run notes (slot-2b, 22 December 2026, 23:28-23:45 EST)

- T012: `mg_studio_tests` built at 9144364660 with the slot's planted switches compiled in (env-gated, uncommitted).
- T013: `MG_PLANT_4227_BEFORE_FIX=1`: offlineEndsRun (wording), offlineEndsHandedInRun, otherChangeEndsHandedInRun and
  factoryRouteSendRefusedOffline fail (C:/GIT/MidiGenesis-tmp/spec-evidence-1223/MG-4227/before-fix.txt).
- T014: no switch set: the 4 programs pass, test_offline_switch_stops_sending included (C:/GIT/MidiGenesis-tmp/spec-evidence-1223/MG-4227/green.txt).
- T015: `MG_PLANT_4227_OVERRIDE_OPEN=1`: offlineEndsHandedInRun and otherChangeEndsHandedInRun fail
  (C:/GIT/MidiGenesis-tmp/spec-evidence-1223/MG-4227/planted-override-open.txt); SC-006 1 of 1.

## Phase 7: Convergence

- [X] T018 Build fix/mg-4227-layer2 and run test_studio_chain_live_network red (liveNetwork removed) and green per FR-005, SC-004 (missing) (run 2026-12-24 on the group branch, slot-2b at e184ec5595, where layer 2 is on main: green in group-logs/g3/test-green-1.log; red with the live source not read (planted-4227-layer2-2026-12-24): runningCallStoppedByOffline, runningListingStoppedByOffline and 3 more slots fail, spec-handover/4227-plants-run-2026-12-24/test-plantA.log)
- [x] T019 Add a Run page case to tests/gui/test_offline_stops_claude_code.cpp: a send of the studio_shell.cpp resolver's route after Offline is refused net.offline per FR-006 (partial)
- [X] T020 Add a resumed-run case (resumeRun with a handed-in provider, then Offline) to tests/gui/test_running_work_follows_offline.cpp per FR-001 (partial)

Run notes T019 (slot-2b, 23:55 EST, build of 08a6d3bcf4): no switch: factoryRunPageSendRefusedOffline and
factoryRouteSendRefusedOffline pass; `MG_PLANT_4227_BEFORE_FIX=1`: both fail at `!out.response.ok`
(C:/GIT/MidiGenesis-tmp/spec-evidence-1223/MG-4227/t019-before-fix.txt). Logs are .txt because the repository ignores *.log.

## Phase 8: Layer 2 on fix/mg-4227-layer2 (from batch Q 2545c2dbc6 with layer 1 a38c25e91e)

Brought in from feat/r7-g010-privacy (MG-2335, needed for the live source only): 617a242b51, f61e12defd, 175093e9b0 (cherry-picked
with -x); not the whole branch. From fix/mg-4227-live-network: eb160a33f6 (the studio chain builds) and the test file of 63b8b1ff84.

- [X] T021 [US2] The transport's running watch: src/qt/llm.cpp `LiveNetworkWatch` in the HTTPS and the plain-HTTP waits, the
  `liveRefusal` field in include/midigenesis/qt/llm.h, reported by `transportFailure` per FR-008 (written, not built)
- [X] T022 [US3] The factory send's running watch: src/qt/factory_cli_route.cpp `CliSender::send` per FR-008, MG-4104 AC-2
  (written, not built)
- [X] T023 [US2] Tests in tests/gui/test_studio_chain_live_network.cpp: runningCallStoppedByOffline,
  runningListingStoppedByOffline, runningCallKeepsGoingWhenUnchanged (written, not built)
- [X] T024 [US3] Test factoryRunningProgramEndedByOffline in tests/gui/test_offline_stops_claude_code.cpp (written, not built)
- [X] T025 Planted fault: MidiGenesis-tmp/spec-handover/planted-4227-layer2.patch (`MG_PLANT_4227_RUNNING_OPEN`, both
  watches off); applied only in the slot for the planted run, never committed (SC-008) (2026-12-24: the old patch no longer
  applies to the layer-2 code on main; its successor planted-4227-layer2-2026-12-24.patch turns both watches off without a
  switch; applied in slot-2b only and reverted: test_studio_chain_live_network (5 slots) and test_offline_stops_claude_code
  (factoryRunningProgramEndedByOffline and 3 more factory slots) fail, spec-handover/4227-plants-run-2026-12-24/test-plantA.log)
- [X] T026 Build mg_studio_tests and mg_qt_tests (targets only) after the gate on Q is through; green run, red run with the
  planted patch, logs into C:/GIT/MidiGenesis-tmp/spec-evidence-1223/MG-4227/ (also closes T016 and T018)
- [X] T027 Open: the AI settings page's loopback detection (src/qt/local_detect.cpp) and the Models panel's local check (done: decided: the Claude batch route and the key check get a live source (T028, lead decision 1); the loopback detection when the AI settings are opened while Offline was chosen stays as MG-589 requires and goes to a new id (C:/GIT/MidiGenesis-tmp/alloc-after-q.md (i), T034))
  (src/gui/ai_connection_wiring.cpp localCheck) set LocalOnly on purpose and get no live source; the Claude batch route and the
  key check (claude_connect_service.cpp) get one only when their config carries it. Decide whether Offline must stop these too
- [X] T028 Lead decision 1: the Claude batch route (src/gui/provider_studio.cpp batchConfig) and the key check (done: governance.connection_sites passed in the combined build of 04e0c32c4d (C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log) and failed with planted-4227-sites.patch (C:/GIT/MidiGenesis-tmp/spec-evidence-1223/MG-4227/joint-23dec-planted-rounds.txt:23))
  (src/qt/claude_connect_service.cpp, src/gui/ai_connection.cpp keyCheckPort, `offlineStopsSource` in src/qt/netpolicy.cpp)
  carry a live source; governance.connection_sites (tests/governance/connection_sites.cmake, connection-sites.txt) per FR-009
  (written; run by hand 01:27 EST: 6 sites OK; planted copy with the batch source removed and a new unlisted site: both named, FAILED as wanted)
- [X] T029 Unreadable settings stop a running call: runningListingStoppedWhenSettingsUnreadable; a stopped sent request is
  net.uncertain_delivery (runningCallStoppedByOffline) (written, not built)
- [X] T030 Offline wording: src/gui/panels.cpp tooltip and docs/guides/ai-composer.md (written; reader EE, rechecks/read-ee-gate1.md items 18 and 24: written right, but "nothing leaves this computer" too wide, a song batch started in a command line goes on while Offline is chosen; both places now say "the studio sends nothing" with that half-sentence (lead 2026-12-23; no test compares the old tooltip: git grep in tests/gui, tests/qt, tests/backlog); open until a reader has seen it and the joint run is green) (done: right on second look, reader GG A7, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md; the joint run of the feature's test is green in C:/GIT/MidiGenesis-tmp/big-gate-1223/logs/w1-t2.log, 59237c219c)
- [X] T031 Open, not mine to change: the studio's Offline check for Claude Code (src/gui/ai_connection_wiring.cpp, MG-4104) (done: both points are answered: the first by T032 (lead decision of 23-12, MG-4104), the redirect test by T033 (redirectIsNeverFollowed))
  reads unreadable settings as "not Offline", so the factory watch goes on when the file cannot be read; a test that the
  loopback detection refuses a redirect off this computer is not written yet
- [X] T032 Lead decision 23-12 (MG-4104): the studio's Offline check for Claude Code counts unreadable settings as Offline (done: test_offline_stops_claude_code, which holds factoryUnreadableSettingsRefused, passed in the combined build of 04e0c32c4d (C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log); with planted-4227-unreadable.patch it failed on build/q-4227, not on the joint build (C:/GIT/MidiGenesis-tmp/spec-evidence-1223/MG-4227/layer2-planted-20261223.txt))
  (src/gui/ai_connection_wiring.cpp); test factoryUnreadableSettingsRefused in tests/gui/test_offline_stops_claude_code.cpp;
  planted MidiGenesis-tmp/spec-handover/planted-4227-unreadable.patch (`MG_PLANT_4227_UNREADABLE_OPEN`) (written, not built;
  replaces the first point of T031)
- [X] T033 Test redirectIsNeverFollowed in tests/qt/test_local_detect.cpp: a redirect off this computer and one to another
  loopback server are both refused and not followed (written, not built; replaces the second point of T031)
- [X] T034 Not changed: searching when the AI settings are opened while Offline was chosen explicitly. MG-589's accepted text (done: recorded for a new id, not changed here: C:/GIT/MidiGenesis-tmp/alloc-after-q.md (i) (MG-589 spec.md:24 and :71 require the search on an explicit settings visit))
  requires it: specs/589-mg-589-local-model-auto-detect/spec.md:24 ("an explicit settings visit is itself the person's
  request") and :71 (acceptance scenario 2: the AI settings page opened, detection probes the loopback ports, with no
  condition on the network mode). Left for the lead (a new MG id would change it)

## Phase 9: The independent reader's points (branch fix/mg-4227-layer2-reader; lead decisions of 23 December)

All tests were written and committed before their fix. Boxes stay open: nothing in this phase is built or run yet, except the check
of T045, which needs no build. Planted faults are switches that exist only in MidiGenesis-tmp/spec-handover/planted-4227-layer2-reader.patch.

- [X] T035 [US4] Tests in tests/gui/test_offline_stops_claude_code.cpp for a factory song: factoryCompleteAnswerKeptOnOffline,
  factoryAnswerEndedWhileOfflineRead, factoryOfflineJustBeforeStart, factoryRunningProgramEndedByOffline per FR-008, FR-010
- [X] T036 [US4] A complete answer is kept: `stopForOffline` in src/qt/claude_cli_provider.cpp, `OfflineWatch` in
  include/midigenesis/qt/offline_watch.h, the send in src/qt/factory_cli_route.cpp per FR-010 (planted: MG_PLANT_4227_ANSWER_LOST)
- [X] T037 [US4] A stopped song is uncertain and Rerun asks: `classify` in src/ai/factory/factory_run.cpp; tests
  runPageStoppedSongAsksBeforeRerun and tests/core_standalone/factory_run_check.cpp per FR-008 (planted: MG_PLANT_4227_NOT_UNCERTAIN)
- [X] T038 [US3] The batch pauses: `Route::sendHold` in include/midigenesis/ai/factory.h, the gate in src/ai/factory/factory_run.cpp,
  the paused Ask step in src/gui/factory_ask_view.cpp; tests offlinePausesResumeGoesOn (tests/gui/test_factory_ask.cpp) and
  factory_run_check per FR-006 (planted: MG_PLANT_4227_BATCH_GOES_ON)
- [X] T039 [US4] Single send: `CliStudioRoute::send` and `stopForOffline` in src/qt/cli_studio_route.cpp, src/gui/ai_connection.cpp,
  the words in src/gui/cli_send_preview.cpp; tests runningProgramEnded, runningCompleteAnswerKept, runningProgramEndedByOtherWindow,
  singleSendOfflineJustBeforeStart per FR-008, FR-010 (planted: MG_PLANT_4227_CLI_WATCH_OFF, _LAST_LOOK_OFF, _NOT_CHARGED)
- [X] T040 [US4] Usage reading: `CliStudioRoute::readUsage` in src/qt/cli_studio_route.cpp; tests runningUsageReadingEndedByOtherWindow
  and, in tests/qt/test_claude_cli_usage_reader.cpp, offlineStopsRunningReading and offlineEndsTheWaitForATurn per FR-008
  (planted: MG_PLANT_4227_USAGE_WATCH_OFF)
- [X] T041 [US2] One more look after the name lookup, and no stop of a finished answer: src/qt/llm.cpp; test
  offlineDuringTheNameLookup in tests/gui/test_studio_chain_live_network.cpp per FR-005 (planted: MG_PLANT_4227_LOOKUP_OPEN)
- [X] T042 [US2] The critique commands: src/cli_ws/studio_host.cpp, `offlineStopsSource` in src/qt/netpolicy.cpp, the exit code in
  src/cli/studio/studio_core.cpp and docs/cli/README.md; tests case 7 of critique_local_ws_check.cpp and case 10 of
  critique_s5a_ws_check.cpp in tests/cli/studio/critique per FR-011 (planted: MG_PLANT_4227_CRITIQUE_OPEN)
- [X] T043 Build mg_studio_tests, mg_qt_tests, mg_core_tests, midigenesis_ws and the stand-in program; run the tests of quickstart.md
  green; logs into C:/GIT/MidiGenesis-tmp/spec-evidence-1223/MG-4227/ (closes T026)
- [X] T044 Apply planted-4227-layer2-reader.patch in the slot, build once, set one switch at a time and see its test fail (SC-006,
  SC-008, SC-009); logs into C:/GIT/MidiGenesis-tmp/spec-evidence-1223/MG-4227/; restore the sources (replaces the patches of T025 and T032)
- [X] T045 governance.connection_sites reads the value of every request and chain: tests/governance/connection_sites.cmake and
  connection-sites.txt per FR-009. Run by hand 03:29 EST: 6 requests and 11 chains pass; with planted-4227-sites.patch (an empty
  source, a source in a comment only, an unlisted request) all three are named and it fails. Open: the run through CTest

## Phase 10: Convergence

- [X] T046 Test in tests/gui/test_studio_chain_live_network.cpp that an HTTP answer that is complete when Offline is read stays the result per FR-010 (partial)

## Phase 11: The second reader's points and the lead's decisions (branch fix/mg-4279-local-only-claude-code, 23 December)

The code of T048 to T050 is written after its tests. Nothing in this phase is built or run yet, so every box stays open; T020 and T046
are written too (offlineEndsResumedRun; completeAnswerKeptOverHttp).

- [X] T047 [US2] Tests nextRequestOfALoopRefused, claudeRoutesRefusedAfterOffline (adapter, batch, key check) and
  retryRefusedAfterOffline in tests/gui/test_studio_chain_live_network.cpp per FR-005, ledger AC-1 and AC-2 (planted:
  MG_PLANT_4227_READ_ONCE, MG_PLANT_4227_ROUTES_OPEN)
- [X] T048 [US2] Offline chosen in the same window: `LiveNetworkWatch::ends` in src/qt/llm.cpp, the retired route in
  src/ai/api_verb_route.cpp, the words in src/gui/ai_song_flow.cpp, src/gui/composer_session.cpp and
  src/orchestration/roles/role.cpp; tests runningCallStoppedFromThisWindow, completeAnswerKeptOverHttp, runningRequestCancelled in
  tests/gui/test_offline_switch_stops_sending.cpp and the retire case of tests/ai/budget/api_verb_route_check.cpp per FR-008, FR-010
  (planted: MG_PLANT_4227_SAME_WINDOW, MG_PLANT_4227_ANSWER_LOST)
- [X] T049 [US2] A request without a body that was given to the connection says that it may already have been sent: `getSent` in
  include/midigenesis/qt/llm.h and src/qt/llm.cpp; test runningListingStoppedByOffline per FR-008
- [X] T050 Case 8 of tests/cli/studio/critique/critique_local_ws_check.cpp: Offline ends a critique that is running per FR-011
  (planted: MG_PLANT_4227_CRITIQUE_OPEN)
- [X] T051 Build and green run of C:/GIT/MidiGenesis-tmp/spec-evidence-1223/MG-4227/RESUME.md, then the red runs with planted-4227-and-4279.patch; logs into C:/GIT/MidiGenesis-tmp/spec-evidence-1223/MG-4227/ (closes T043, T044)
