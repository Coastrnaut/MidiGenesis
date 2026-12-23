# Converge: MG-4227 (layer 1 at 15a57fc820; layer 2 on fix/mg-4227-layer2, reader's points on fix/mg-4227-layer2-reader at 4975e25177)

Read against the code. Layer 1 was built and run in slot-2b on 22 December 2026 (evidence/). **Layer 2 is written and not built or run:
no row marked "not run" is proven.** Only governance.connection_sites was run (by hand, it needs no build).
Tests in tests/gui unless a path is given. Planted switches are in MidiGenesis-tmp/spec-handover (planted-4227-layer2-reader.patch).

| Item | Where it is met | Test | Gap |
|------|-----------------|------|-----|
| FR-001 | src/gui/composer_session.cpp:308 | offlineEndsHandedInRun, red with MG_PLANT_4227_OVERRIDE_OPEN | a resumed run has no own test (T020) |
| FR-002 | composer_session.cpp:482-483 | offlineEndsHandedInRun, otherChangeEndsHandedInRun | none |
| FR-003 | composer_session.cpp:483 | equalSettingsKeepHandedInRun | none |
| FR-004 | composer_session.cpp:486; src/gui/mainwindow.cpp:572 | offlineEndsRun, offlineEndsHandedInRun | none |
| FR-005 | liveNetwork at every studio chain (connection-sites.txt); after the name lookup src/qt/llm.cpp:357 | test_studio_chain_live_network: heldChainRefusedAfterOffline, offlineDuringTheNameLookup | not run |
| FR-006 | src/qt/factory_cli_route.cpp:26, :46, :119; src/ai/factory/factory_run.cpp:792-798, :816, :870, :1278; src/gui/factory_ask_view.cpp:239 | factoryRouteSendRefusedOffline and factoryRunPageSendRefusedOffline (run, layer 1); factoryOfflineJustBeforeStart, factoryUnreadableSettingsRefused; test_factory_ask offlinePausesResumeGoesOn; core.factory_run | the pause, the last look and unreadable settings: not run |
| FR-007 | mocks and the stand-in only; planted switches in patches only | evidence/planted-override-open.txt | none |
| FR-008 | HTTP: src/qt/llm.cpp:202, :249, :411. Claude Code: include/midigenesis/qt/offline_watch.h; factory_cli_route.cpp:73-77; src/qt/cli_studio_route.cpp:469, :633-641 (send), :1193, :1276-1288, :1318, :1408 (usage); words src/gui/cli_send_preview.cpp:274; uncertain factory_run.cpp:236 | runningCallStoppedByOffline, runningListingStoppedByOffline, runningListingStoppedWhenSettingsUnreadable; test_offline_stops_claude_code: factoryRunningProgramEndedByOffline, runPageStoppedSongAsksBeforeRerun, runningProgramEnded, runningProgramEndedByOtherWindow, runningUsageReadingEndedByOtherWindow; tests/qt/test_claude_cli_usage_reader.cpp: offlineStopsRunningReading, offlineEndsTheWaitForATurn | not run |
| FR-009 | tests/governance/connection_sites.cmake, connection-sites.txt | run by hand: 6 requests, 11 chains OK; planted-4227-sites.patch: three faults named | not run through CTest |
| FR-010 | src/qt/claude_cli_provider.cpp:41, :111; factory_cli_route.cpp:76; cli_studio_route.cpp:641; HTTP llm.cpp:249, :411 | factoryCompleteAnswerKeptOnOffline, factoryAnswerEndedWhileOfflineRead, runningCompleteAnswerKept | not run; the HTTP part has no test (T046) |
| FR-011 | src/cli_ws/studio_host.cpp:673, :704; src/cli/studio/studio_core.cpp:118, :171 | cli.studio_critique.local_qwen case 7, cli.studio_critique_s5a_loopback case 10 | not run; stopping a running critique has no own test (same transport watch as FR-008) |
| SC-001 | | offlineEndsHandedInRun | none |
| SC-002 | | equalSettingsKeepHandedInRun | none |
| SC-003 | | offlineEndsHandedInRun, status check | none |
| SC-004 | | heldChainRefusedAfterOffline | not run |
| SC-005 | | factoryRouteSendRefusedOffline: net.offline, 0 starts | none |
| SC-006 | | MG_PLANT_4227_OVERRIDE_OPEN caught 1 of 1 | none |
| SC-007 | | the tests of FR-008; runningCallKeepsGoingWhenUnchanged | not run |
| SC-008 | | MG_PLANT_4227_HTTP_WATCH_OFF, _CLI_WATCH_OFF, _USAGE_WATCH_OFF | not run |
| SC-009 | | factoryCompleteAnswerKeptOnOffline, runningCompleteAnswerKept; MG_PLANT_4227_ANSWER_LOST | not run |
| SC-010 | | offlinePausesResumeGoesOn, core.factory_run; MG_PLANT_4227_BATCH_GOES_ON | not run |
| SC-011 | | offlineDuringTheNameLookup; MG_PLANT_4227_LOOKUP_OPEN | not run |
| SC-012 | | the two critique tests of FR-011; MG_PLANT_4227_CRITIQUE_OPEN | not run |

MG-4227 is recorded only when both layers are gated.
