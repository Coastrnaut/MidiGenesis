# Outside converge: MG-4198

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g1 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this feature)
- Outcome: **gaps** (one open plant-proof task; every FR and SC is reached and tested)

Product entry points and chains (all at 8d6b3e0d23):
- Studio send: src/gui/cli_send_preview.cpp:231,240 -> `CliStudioRoute::readUsage` (src/qt/cli_studio_route.cpp:1344)
  -> own state file `usageStatePath` (:1132-1133, `ai::usageStateFileName` src/ai/cli_usage_reader.cpp:230), takeover and
  refusal (:1139-1176, :1458-1471, :1556); `check`/`send` (:583,:617) -> `storedUsageHold` (:591,:648 -> :1060-1081).
- Run page (song factory): src/gui/studio_shell.cpp:1541 -> `storedUsageHold`; src/gui/factory_ask_view.cpp:445 -> readUsage;
  reply readings via `shareReplyReading` (studio_shell.cpp:1535 -> cli_studio_route.cpp:1244).
- CLI factory: src/cli_ws/factory_host.cpp:145,152 -> readUsage; `factory usage --clear-suspected` factory_host.cpp:194 ->
  `clearSuspectedStop` (cli_studio_route.cpp:1214-1223).
- Extra-usage note beside the state: `extraUsageMark` cli_studio_route.cpp:922.

| Item | (a) caller from a product entry point | (b) registered gate test (labels, result) | (c) promise text, checked? | Verdict |
|---|---|---|---|---|
| FR-001 own state file per login | readUsage chain above (:1132,:1344) | test_claude_cli_usage_reader `twoLoginsKeepTheirOwnState` (tier_gate, Passed) | n/a | met |
| FR-002 name holds 16 hex digits only | cli_usage_reader.cpp:230 | test_claude_cli_usage_reader, core.cli_usage_reader (tier_gate, Passed) | n/a | met |
| FR-003 takeover of the v3 file, never written | prepareUsageState :1139-1176 (from beginUsageRun :1207) | `previousFileTakenOver`, `olderProgramFileIsNeverTouched` (Passed) | log line "state taken over from midigenesis-claude-usage-shared-v3.json" (:1176), checked in test | met |
| FR-004 unreadable previous file refuses `cli.usage.state_unreadable` | :1068-1081, :1149-1169 | `unreadableStateStopsReads` (Passed) | message "check the file and then repair or remove it" checked in test | met |
| FR-005 unreadable own file refuses, never overwritten | :1147,:1163,:1471,:1556 | `unreadableStateStopsReads` (Passed) | as above | met |
| FR-006 reads take turns; one reading per login | readUsage :1344 onward | `sixtyLanesWhileAnotherLoginReads`, cli.factory_auto_usage (tier_gate, Passed) | n/a | met |
| FR-007 clear only own file; unreadable clears nothing | factory_host.cpp:194 -> :1214-1223 | `clearingWhenTheStateTurnsUnreadableClearsNothing` (Passed) | "folder stop cleared ..." / "no folder stop was set" (factory_host.cpp:199-200); "; no stop was cleared" (:1223) checked in test | met; plant proof open (T015) |
| FR-008 start log names login by 16 hex digits | logReadStart :1188 | `twoLoginsKeepTheirOwnState` (Passed) | n/a | met |
| FR-009 reply reading into own file only | studio_shell.cpp:1535 -> shareReplyReading :1244 | `extraUsageBesideTheStateBindsALanesOwnReply` (Passed) | n/a | met |
| FR-010 extra-usage note beside the state, 24 h stop | :922 and readUsage | `extraUsageWhileTheStateIsLockedHoldsEveryLane`, `extraUsageNoteThatCannotBeReadIsNamed`, core.cli_send_guard, core.factory_reset_wait (Passed) | pause names the file, checked in test | met; plant proof open (T015) |
| FR-011 studio send and Run page look at stored state | :591,:648 (send), studio_shell.cpp:1541 (Run page) | `typedFiguresMeetThePreviousProgramsExtraUsage`, `typedFiguresMeetALockedStateFile` (Passed) | refusal codes checked | met |
| SC-001 cases 5a-5c | readUsage | `twoLoginsKeepTheirOwnState` (Passed) | n/a | met |
| SC-002 A's failure count unchanged by B | readUsage | same (Passed) | n/a | met |
| SC-003 folder stop survives takeover; damaged gives 0 reads | :1139-1176 | `previousFileTakenOver`, `unreadableStateStopsReads` (Passed) | n/a | met |
| SC-004 60 lanes, 1 read | readUsage | `sixtyLanesWhileAnotherLoginReads` (Passed) | n/a | met |
| SC-005 no path in names | :230 | `twoLoginsKeepTheirOwnState` (Passed) | n/a | met |
| SC-006 unreadable note: 0 reads, file named | readUsage | `extraUsageNoteThatCannotBeReadIsNamed` (Passed) | file named, checked | met |
| SC-007 studio send / Run page refusal | :591,:648, studio_shell.cpp:1541 | `typedFiguresMeet...` (Passed) | codes checked | met |
| T015 planted guards turn the tests red | open, no saved log in the spec folder | n/a | n/a | gap: open task (low) |

All of test_claude_cli_usage_reader runs as one registered test (Qt test binary, tier_gate, Passed in join-r1-product.log).

Gaps: 1 (T015: the five planted reverts of FR-010/FR-007 are not shown red with a saved log). First gap: T015 plant proof.
