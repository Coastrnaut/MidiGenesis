# Converge: MG-4227 (fix/mg-4227-layer1 at 15a57fc820; layer 2 on fix/mg-4227-live-network at 5115133a57)

Read against the code and the slot-2b runs of 22 December 2026 (evidence/). Layer 2 is written but not compiled or run.

| Item | Where it is met | Proof | Gap |
|------|-----------------|-------|-----|
| FR-001 | src/gui/composer_session.cpp:303-308 (handed-in branch notes the network key) | offlineEndsHandedInRun (tests/gui/test_running_work_follows_offline.cpp:177) red with MG_PLANT_4227_OVERRIDE_OPEN | resumeRun(provider) takes the same branch but has no own test (F3) |
| FR-002 | composer_session.cpp networkSettingsChanged (MG-4105 path, now reached) | offlineEndsHandedInRun, otherChangeEndsHandedInRun (:207): cancelled, 0 further requests, rows kept | none |
| FR-003 | same compare of keys | equalSettingsKeepHandedInRun (:194) | none |
| FR-004 | composer_session.cpp:486 wording; src/gui/mainwindow.cpp:569 offline source | offlineEndsRun (:130), offlineEndsHandedInRun; red with MG_PLANT_4227_BEFORE_FIX | none |
| FR-005 | layer 2: liveNetwork at 6 studio chain builds (eb160a33f6) | test_studio_chain_live_network (63b8b1ff84), never compiled | not built or run (F1) |
| FR-006 | src/qt/factory_cli_route.cpp:25; src/gui/factory_ask_view.cpp:387; src/gui/studio_shell.cpp:1104 | factoryRouteSendRefusedOffline (tests/gui/test_offline_stops_claude_code.cpp:312), Ask view only; red with MG_PLANT_4227_BEFORE_FIX | Run page resolver not tested (F2) |
| FR-007 | mocks and stand-in only; switches uncommitted | evidence/planted-override-open.log | none |
| SC-001 | | offlineEndsHandedInRun: ends within 10 s, requests unchanged | none |
| SC-002 | | equalSettingsKeepHandedInRun | none |
| SC-003 | | offlineEndsHandedInRun status check | none |
| SC-004 | layer 2 | heldChainRefusedAfterOffline (not run) | F1 |
| SC-005 | | factoryRouteSendRefusedOffline: net.offline, no FAKE_CLAUDE_COUNT line | none |
| SC-006 | | MG_PLANT_4227_OVERRIDE_OPEN caught 1 of 1 | none |

Findings: F1 missing (HIGH) layer 2 run; F2 partial (MEDIUM) Run page; F3 partial (LOW) resumed run.
MG-4227 is recorded only when both layers are gated.
