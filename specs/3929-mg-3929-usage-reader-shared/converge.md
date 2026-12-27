# MG-3929 converge (2026-12-22, agent-guard, by reading; run column filled from the batch Q build)

Code: integ/w1-batch-q 9b94a5eef2 plus fix/mg-3929-studio-window 8470fe77b4 (amendment 001). Tests: tests/qt/test_claude_cli_usage_reader.cpp (U),
tests/ai/cli_usage_reader_check.cpp (core.cli_usage_reader_check, C), tests/gui/test_factory_ask.cpp (A),
tests/gui/test_factory_panel.cpp (P). "Run": integ/w1-batch-q ea9b337c4e (8470fe77b4, bb1c08073b, cd78d953e5), 2026-12-23 00:26 EST, 70 of 70 tests passed.

| Requirement | Code | Test | Run |
|---|---|---|---|
| FR-001 read limit 300 s, wait 390 s | cli_studio_route.cpp readUsage | U slowAnswerBelowAndAboveTheLimit | test_claude_cli_usage_reader slowAnswerBelowAndAboveTheLimit: pass |
| FR-001 a run whose wait ran out starts no read | readUsage Next::Wait | **none** (gap, a30) | - |
| FR-002 shared reading used, also after a send | readUsage look() | U fourRunsReadOnce, rejectedSharedFilesForceARead | test_claude_cli_usage_reader fourRunsReadOnce: pass; test_claude_cli_usage_reader rejectedSharedFilesForceARead: pass |
| FR-002a (amendment) older than the last studio send counts as none | readUsage look() | U studioReplyWithoutEventReadsAfresh | test_claude_cli_usage_reader studioReplyWithoutEventReadsAfresh: pass |
| FR-003 only good reads and reply events write it; newest counts | shareReplyReading, mergeSharedReading | U replyEventIsTheSharedReading | test_claude_cli_usage_reader replyEventIsTheSharedReading: pass |
| FR-004 one log line marked shared | readUsage | U fourRunsReadOnce | test_claude_cli_usage_reader fourRunsReadOnce: pass |
| FR-005 headings without figures fail | cli_usage_reader.cpp | U headingsWithoutFiguresAreRetriedAndHeld | test_claude_cli_usage_reader headingsWithoutFiguresAreRetriedAndHeld: pass |
| FR-006 unknown never 0 % | readUsage, guard | U unknownIsNeverZero | test_claude_cli_usage_reader unknownIsNeverZero: pass |
| FR-007 600 s age, 100 % stop, five-hour pause unchanged | cli_send_guard.cpp | U weeklyStopAndFiveHourPause | test_claude_cli_usage_reader weeklyStopAndFiveHourPause: pass |
| FR-008 reply event settles the receipt | factory_run.cpp usageFromReply | U replyEventIsTheSharedReading, A extraUsageInReplyStopsTheBatch | test_claude_cli_usage_reader replyEventIsTheSharedReading: pass; test_factory_ask extraUsageInReplyStopsTheBatch: pass |
| FR-009 statuses (allowed_warning sends) | readingFromStream | U replyEventIsTheSharedReading, replyStatusesAndExtraUsage | test_claude_cli_usage_reader replyEventIsTheSharedReading: pass; test_claude_cli_usage_reader replyStatusesAndExtraUsage: pass |
| FR-010 60 s hold after a failed read | decideUsageStep | U headingsWithoutFiguresAreRetriedAndHeld | test_claude_cli_usage_reader headingsWithoutFiguresAreRetriedAndHeld: pass |
| FR-011 waiting runs look every 250 ms | readUsage | U manyLanesOneHangThenAnswer | test_claude_cli_usage_reader manyLanesOneHangThenAnswer: pass |
| FR-012 one try per recorded failure | chargedFailures_ | U manyLanesFourFailuresAllPause | test_claude_cli_usage_reader manyLanesFourFailuresAllPause: pass |
| FR-013 test folders refused for the real program | testFolderRefusal | U realRouteRefusesTestFolders | test_claude_cli_usage_reader realRouteRefusesTestFolders: pass |
| FR-014 extra usage stops and holds 24 h | shareReplyReading, guard | U replyStatusesAndExtraUsage | test_claude_cli_usage_reader replyStatusesAndExtraUsage: pass |
| FR-014a (amendment) every studio reply shared, after it is saved | send(), cliEnv, Run page | U studioSecondSendUsesTheReplyReading, studioExtraUsageInReplyStopsTheNextSend; A extraUsageInReplyStopsTheBatch | test_claude_cli_usage_reader studioSecondSendUsesTheReplyReading: pass; test_claude_cli_usage_reader studioExtraUsageInReplyStopsTheNextSend: pass; test_factory_ask extraUsageInReplyStopsTheBatch: pass |
| FR-014b (amendment) stored hold before every studio send | storedUsageHold, check(), send(), RunOptions::usageHold | U studioTypedFiguresDoNotEndTheExtraUsageHold; P runPageTypedFiguresHonourTheStoredHold | test_claude_cli_usage_reader studioTypedFiguresDoNotEndTheExtraUsageHold: pass; test_factory_panel runPageTypedFiguresHonourTheStoredHold: pass |
| FR-015 utilization above 1 is 100 % | readingFromStream | C (1.02 case) | core.cli_usage_reader: Passed |
| FR-016 schema | replaced by MG-4108 (amendment A3) | - | - |
| FR-017 studio guard codes | cli_send_guard.cpp | U replyEventIsTheSharedReading, replyStatusesAndExtraUsage | test_claude_cli_usage_reader replyEventIsTheSharedReading: pass; test_claude_cli_usage_reader replyStatusesAndExtraUsage: pass |
| FR-018 unseen failures cost tries | chargedFailures_ | U unseenFailuresStillCostTries | test_claude_cli_usage_reader unseenFailuresStillCostTries: pass |
| FR-019 a failed write leaves no lane on older content | invalid marker (MG-4108, amendment A3) | U heldSharedFileNeverLeavesTheOlderReading | test_claude_cli_usage_reader heldSharedFileNeverLeavesTheOlderReading: pass |
| FR-019 the log line of a lost write | logShareWriteFailure | **none** (gap, a30) | - |

Gaps: 2 of 27 rows have no test (FR-001 wait ran out, FR-019 log line). They are not covered by this fix and are named
here, so they are not taken for tested. Planted faults: see amendments/001.md.
