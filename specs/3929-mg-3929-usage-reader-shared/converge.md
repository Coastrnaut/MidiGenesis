# MG-3929 converge (2026-12-22, agent-guard, by reading; nothing built or run yet)

Code: integ/w1-batch-q 9b94a5eef2 plus fix/mg-3929-studio-window 8470fe77b4 (amendment 001). Tests: tests/qt/test_claude_cli_usage_reader.cpp (U),
tests/ai/cli_usage_reader_check.cpp (core.cli_usage_reader_check, C), tests/gui/test_factory_ask.cpp (A),
tests/gui/test_factory_panel.cpp (P). "Run" stays open until the build of 8470fe77b4 has run them.

| Requirement | Code | Test | Run |
|---|---|---|---|
| FR-001 read limit 300 s, wait 390 s | cli_studio_route.cpp readUsage | U slowAnswerBelowAndAboveTheLimit | open |
| FR-001 a run whose wait ran out starts no read | readUsage Next::Wait | **none** (gap, a30) | - |
| FR-002 shared reading used, also after a send | readUsage look() | U fourRunsReadOnce, rejectedSharedFilesForceARead | open |
| FR-002a (amendment) older than the last studio send counts as none | readUsage look() | U studioReplyWithoutEventReadsAfresh | open |
| FR-003 only good reads and reply events write it; newest counts | shareReplyReading, mergeSharedReading | U replyEventIsTheSharedReading | open |
| FR-004 one log line marked shared | readUsage | U fourRunsReadOnce | open |
| FR-005 headings without figures fail | cli_usage_reader.cpp | U headingsWithoutFiguresAreRetriedAndHeld | open |
| FR-006 unknown never 0 % | readUsage, guard | U unknownIsNeverZero | open |
| FR-007 600 s age, 100 % stop, five-hour pause unchanged | cli_send_guard.cpp | U weeklyStopAndFiveHourPause | open |
| FR-008 reply event settles the receipt | factory_run.cpp usageFromReply | U replyEventIsTheSharedReading, A extraUsageInReplyStopsTheBatch | open |
| FR-009 statuses (allowed_warning sends) | readingFromStream | U replyEventIsTheSharedReading, replyStatusesAndExtraUsage | open |
| FR-010 60 s hold after a failed read | decideUsageStep | U headingsWithoutFiguresAreRetriedAndHeld | open |
| FR-011 waiting runs look every 250 ms | readUsage | U manyLanesOneHangThenAnswer | open |
| FR-012 one try per recorded failure | chargedFailures_ | U manyLanesFourFailuresAllPause | open |
| FR-013 test folders refused for the real program | testFolderRefusal | U realRouteRefusesTestFolders | open |
| FR-014 extra usage stops and holds 24 h | shareReplyReading, guard | U replyStatusesAndExtraUsage | open |
| FR-014a (amendment) every studio reply shared, after it is saved | send(), cliEnv, Run page | U studioSecondSendUsesTheReplyReading, studioExtraUsageInReplyStopsTheNextSend; A extraUsageInReplyStopsTheBatch | open |
| FR-014b (amendment) stored hold before every studio send | storedUsageHold, check(), send(), RunOptions::usageHold | U studioTypedFiguresDoNotEndTheExtraUsageHold; P runPageTypedFiguresHonourTheStoredHold | open |
| FR-015 utilization above 1 is 100 % | readingFromStream | C (1.02 case) | open |
| FR-016 schema | replaced by MG-4108 (amendment A3) | - | - |
| FR-017 studio guard codes | cli_send_guard.cpp | U replyEventIsTheSharedReading, replyStatusesAndExtraUsage | open |
| FR-018 unseen failures cost tries | chargedFailures_ | U unseenFailuresStillCostTries | open |
| FR-019 a failed write leaves no lane on older content | invalid marker (MG-4108, amendment A3) | U heldSharedFileNeverLeavesTheOlderReading | open |
| FR-019 the log line of a lost write | logShareWriteFailure | **none** (gap, a30) | - |

Gaps: 2 of 27 rows have no test (FR-001 wait ran out, FR-019 log line). They are not covered by this fix and are named
here, so they are not taken for tested. Planted faults: see amendments/001.md.
