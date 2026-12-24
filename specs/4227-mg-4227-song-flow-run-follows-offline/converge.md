# Outside converge: MG-4227

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g3 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this group)
- Outcome: **converged**

Tests: names and labels from ctest-8d6b-names.tsv; results from join-r1-product.log (product guards, slot-5 at 8d6b3e0d23).

Re-read at 8d6b3e0d23 against the code (line references checked in this copy). Entry points: the studio window's Models
panel network mode (src/gui/panels.cpp), composer session runs (src/gui/mainwindow.cpp:673-676), every studio chain
(src/gui/ai_connection.cpp:56, :318), the transport (src/qt/llm.cpp), the Factory tab (src/gui/factory_ask_view.cpp:441,
src/gui/studio_shell.cpp:1163 -> src/qt/factory_cli_route.cpp:26, :52-54, :83), and the command line critique
(src/cli_ws/studio_host.cpp:682).

| Item | (a) Product caller | (b) Gate test, labels, result | (c) Promise text checked |
|---|---|---|---|
| FR-001 handed-in provider run notes the network key | ComposerSessionService::chooseProvider src/gui/composer_session.cpp:468, :479 | test_running_work_follows_offline (tier_gate) Passed (offlineEndsHandedInRun, offlineEndsResumedRun) | - |
| FR-002 / FR-003 changed vs equal settings | composer_session.cpp:723-731 | same, Passed | - |
| FR-004 Offline wording | composer_session.cpp:728 with offline source mainwindow.cpp:675 | same, Passed | "Offline stopped the run; the results that arrived are kept." checked |
| FR-005 every studio chain reads current settings | ai_connection.cpp:56 (offlineStopsSource), :318 (perUserNetworkSettingsSource) | test_studio_chain_live_network (tier_gate) Passed | - |
| FR-006 factory routes check stored mode | factory_ask_view.cpp:441, studio_shell.cpp:1163 -> factory_cli_route.cpp:26, :52-54 | test_offline_stops_claude_code (tier_gate) Passed (factoryRouteSendRefusedOffline, Run page case); test_factory_ask (tier_gate) Passed | net.offline checked |
| FR-007 mocks only, planted fault | test-only | the programs above Passed | - |
| FR-008 a running call is stopped | llm.cpp:203-261 LiveNetworkWatch (HTTPS and plain HTTP waits, :261, :438); factory_cli_route.cpp:83 OfflineWatch | test_studio_chain_live_network (runningCallStoppedByOffline), test_offline_stops_claude_code (factoryRunningProgramEndedByOffline) Passed | net.uncertain_delivery text checked |
| FR-009 every request site reads live settings or is listed | source scan | governance.connection_sites (governance;tier_fast;tier_gate) Passed | - |
| FR-010 a complete answer is kept | claude_cli_provider stopForOffline, llm.cpp finished-answer check | test_offline_stops_claude_code (factoryCompleteAnswerKeptOnOffline), test_studio_chain_live_network Passed | - |
| FR-011 critique commands refuse Offline (exit 7, 0 connections) | studio_host.cpp:682 | core.studio_critique_local_qwen (tier_gate) Passed (case 8) | - |
| SC-001..SC-012 | as above | test_running_work_follows_offline, test_studio_chain_live_network, test_offline_stops_claude_code, test_verb_api_route_follows_limits, test_local_detect, test_claude_cli_usage_reader (all tier_gate) Passed | - |

Money/egress/lost work: Offline stops new and running sends across the studio, the factory and the CLI critique; a
complete answer that arrived is kept; a stopped batch pauses with 0 songs marked failed (SC-010). No gap.

---

## Earlier converge in this folder (kept as written; not relied on)

# Converge: MG-4227 (layer 1 at 15a57fc820; layer 2 with the points of both readers on fix/mg-4279-local-only-claude-code)

Read against the code. Layer 1 was built and run in slot-2b on 22 December 2026 (C:/GIT/MidiGenesis-tmp/spec-evidence-1223/MG-4227/). Update, 23 December 2026 (joint branch
trial/offline-cost): layer 2 is built and run. The 183 joint tests, which hold every test named below, passed on cef5a4eaf1
(C:/GIT/MidiGenesis-tmp/spec-evidence-1223/MG-4227/joint-23dec-green.txt); each MG_PLANT_4227_* switch of planted-4227-and-4279-joint.patch, set alone, turned its tests red,
and planted-4227-sites.patch turned governance.connection_sites red (C:/GIT/MidiGenesis-tmp/spec-evidence-1223/MG-4227/joint-23dec-planted-switched.txt,
C:/GIT/MidiGenesis-tmp/spec-evidence-1223/MG-4227/joint-23dec-planted-rounds.txt). The rows that said "not run" are proven by those logs.
Tests in tests/gui unless a path is given. Planted switches are in MidiGenesis-tmp/spec-handover (planted-4227-and-4279.patch).

| Item | Where it is met | Test | Gap |
|------|-----------------|------|-----|
| Ledger AC-1 (the next send of a tool loop is refused) | every request of a loop goes through the one chain it holds: src/gui/ai_connection.cpp:294, judged at src/qt/llm.cpp:358 | test_studio_chain_live_network: nextRequestOfALoopRefused (through the window, MOCK server; two requests of one chain, no musical tool called between them), heldChainRefusedAfterOffline; red with MG_PLANT_4227_READ_ONCE | none (proven in the joint run) |
| Ledger AC-2, the Claude adapter | src/qt/claude.cpp:298 | claudeRoutesRefusedAfterOffline (adapter); red with MG_PLANT_4227_ROUTES_OPEN | none (proven in the joint run) |
| Ledger AC-2, the Claude batch | src/qt/claude_batch.cpp:115; src/gui/provider_studio.cpp:482 | claudeRoutesRefusedAfterOffline (batch); red with _ROUTES_OPEN | none (proven in the joint run) |
| Ledger AC-2, the key check | src/qt/claude_connect_service.cpp:55; src/gui/ai_connection.cpp:46 | claudeRoutesRefusedAfterOffline (key check); red with _ROUTES_OPEN | none (proven in the joint run) |
| Ledger AC-2, the model list | src/qt/localserver.cpp:69 | runningListingStoppedByOffline (stopped while it runs) | none (proven in the joint run) |
| Ledger AC-2, a retry | the studio's own chains never retry by themselves (MG-585; src/gui/ai_connection.cpp:320); the one retry loop of the shared factory sends through the same transport: src/ai/keys/budget.cpp:541, src/qt/llm.cpp:671 | retryRefusedAfterOffline (a chain of the factory with one retry allowed; 429, Offline stored during the wait); red with _ROUTES_OPEN | none (proven in the joint run) |
| FR-001 | src/gui/composer_session.cpp:308 | offlineEndsHandedInRun, red with MG_PLANT_4227_OVERRIDE_OPEN; offlineEndsResumedRun | none (the resumed run: offlineEndsResumedRun passes in the joint run) |
| FR-002 | composer_session.cpp:482-483 | offlineEndsHandedInRun, otherChangeEndsHandedInRun | none |
| FR-003 | composer_session.cpp:483 | equalSettingsKeepHandedInRun | none |
| FR-004 | composer_session.cpp:486; src/gui/mainwindow.cpp:572 | offlineEndsRun, offlineEndsHandedInRun | none |
| FR-005 | liveNetwork at every studio chain (connection-sites.txt); after the name lookup src/qt/llm.cpp:357 | test_studio_chain_live_network: heldChainRefusedAfterOffline, offlineDuringTheNameLookup | none (proven in the joint run) |
| FR-006 | src/qt/factory_cli_route.cpp:26, :46, :119; src/ai/factory/factory_run.cpp:792-798, :816, :870, :1278; src/gui/factory_ask_view.cpp:239 | factoryRouteSendRefusedOffline and factoryRunPageSendRefusedOffline (run, layer 1); factoryOfflineJustBeforeStart, factoryUnreadableSettingsRefused; test_factory_ask offlinePausesResumeGoesOn; core.factory_run | none (the pause, the last look and unreadable settings: green, and red with _BATCH_GOES_ON, _LAST_LOOK_OFF, _UNREADABLE_OPEN) |
| FR-007 | mocks and the stand-in only; planted switches in patches only | C:/GIT/MidiGenesis-tmp/spec-evidence-1223/MG-4227/planted-override-open.txt | none |
| FR-008 | HTTP: src/qt/llm.cpp:202-231, :263, :425, words :483-493; Offline chosen in the same window :208-218, src/ai/api_verb_route.cpp:297, src/gui/ai_song_flow.cpp:232-234, composer_session.cpp:119, src/orchestration/roles/role.cpp:129. Claude Code: include/midigenesis/qt/offline_watch.h; factory_cli_route.cpp:73-77; src/qt/cli_studio_route.cpp:469, :633-641 (send), :1193, :1276-1288, :1318, :1408 (usage); words src/gui/cli_send_preview.cpp:274; uncertain factory_run.cpp:236 | runningCallStoppedFromThisWindow (this window and another one; no answer and a part of one), test_offline_switch_stops_sending: runningRequestCancelled (the window's own way), core.api_verb_route retire case; red with MG_PLANT_4227_SAME_WINDOW; runningCallStoppedByOffline, runningListingStoppedByOffline, runningListingStoppedWhenSettingsUnreadable; test_offline_stops_claude_code: factoryRunningProgramEndedByOffline, runPageStoppedSongAsksBeforeRerun, runningProgramEnded, runningProgramEndedByOtherWindow, runningUsageReadingEndedByOtherWindow; tests/qt/test_claude_cli_usage_reader.cpp: offlineStopsRunningReading, offlineEndsTheWaitForATurn | none (proven in the joint run) |
| FR-009 | tests/governance/connection_sites.cmake, connection-sites.txt | run by hand: 6 requests, 11 chains OK; planted-4227-sites.patch: three faults named | none (green through CTest in the joint run; red with planted-4227-sites.patch) |
| FR-010 | src/qt/claude_cli_provider.cpp:41, :111; factory_cli_route.cpp:76; cli_studio_route.cpp:641; HTTP llm.cpp:215, :263, :425 | factoryCompleteAnswerKeptOnOffline, factoryAnswerEndedWhileOfflineRead, runningCompleteAnswerKept; completeAnswerKeptOverHttp (both windows, chat and listing), red with MG_PLANT_4227_ANSWER_LOST | none (proven in the joint run) |
| FR-011 | src/cli_ws/studio_host.cpp:673, :704; src/cli/studio/studio_core.cpp:118, :171 | cli.studio_critique.local_qwen case 7, cli.studio_critique_s5a_loopback case 10 | none (green; red with _CRITIQUE_OPEN); stopping a running critique: case 8 of cli.studio_critique.local_qwen; `s5a` uses the same call and has no own case for it |
| SC-001 | | offlineEndsHandedInRun | none |
| SC-002 | | equalSettingsKeepHandedInRun | none |
| SC-003 | | offlineEndsHandedInRun, status check | none |
| SC-004 | | heldChainRefusedAfterOffline | none (proven in the joint run) |
| SC-005 | | factoryRouteSendRefusedOffline: net.offline, 0 starts | none |
| SC-006 | | MG_PLANT_4227_OVERRIDE_OPEN caught 1 of 1 | none |
| SC-007 | | the tests of FR-008; runningCallKeepsGoingWhenUnchanged | none (proven in the joint run) |
| SC-008 | | MG_PLANT_4227_HTTP_WATCH_OFF, _CLI_WATCH_OFF, _USAGE_WATCH_OFF | none (proven in the joint run) |
| SC-009 | | factoryCompleteAnswerKeptOnOffline, runningCompleteAnswerKept; MG_PLANT_4227_ANSWER_LOST | none (proven in the joint run) |
| SC-010 | | offlinePausesResumeGoesOn, core.factory_run; MG_PLANT_4227_BATCH_GOES_ON | none (proven in the joint run) |
| SC-011 | | offlineDuringTheNameLookup; MG_PLANT_4227_LOOKUP_OPEN | none (proven in the joint run) |
| SC-012 | | the two critique tests of FR-011; MG_PLANT_4227_CRITIQUE_OPEN | none (proven in the joint run) |

MG-4227 is recorded only when both layers are gated.
