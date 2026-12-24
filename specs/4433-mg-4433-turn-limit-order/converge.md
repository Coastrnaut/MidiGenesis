# Outside converge: MG-4433

- date 2026-12-24
- commit fc642405e1
- batch batch-00
- outcome gaps (2)

Entry point: by the spec (Assumptions) the tool loop runs only in mg_real_run's experiment lanes; the studio, the factory, the CLI and the
MCP server have no tool loop on this path. Chain: `mg_real_run ... --backend cli` (CMakeLists.txt:79-81, option MIDIGENESIS_BUILD_REAL_RUN;
tests/tools/real_validation.cpp:2527-2562 parses `--backend`) -> cell callers real_validation.cpp:6045 and :7715 -> `runCliLoopCell` :2925
-> `clibridge::runCliToolLoop` :3115 (tests/tools/cli_bridge/cli_tool_loop.cpp) -> hold `server.setHold` cli_tool_loop.cpp:390-397 ->
`TurnLimit::claim` :175 (counts :191-192) -> host server tests/tools/cli_bridge/bridge_host.cpp:224 (held line stays first), :196-197; no
service after the program ended :281-297; record `calls_held` :489; timeout :420-422. Stand-in: tests/tools/cli_bridge/bridge_fake_cli.cpp:7,
:40, :145 (`MG_FAKE_CLAUDE_CALL_FIRST`). This is the experiment runner, not a product window or command, which is the scope the spec sets;
it is not counted as a gap.
Tests: `test_cli_tool_loop` (tests/qt/test_cli_tool_loop.cpp:239-350; tier_gate; Passed), neighbours `test_cli_bridge_host` and
`test_cli_bridge_server` (tier_gate; Passed). Plant patches: C:/GIT/MidiGenesis-tmp/mg4119-logs/mg4433-plants/
(p1-hold-lets-everything-through, ss1-serve-after-the-program-ended, ss2-any-tool-use-lets-a-call-through).

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 n-th call served only after n bridge tool uses within the budget (amendment 001 rule 1) | real_validation.cpp:3115 -> cli_tool_loop.cpp:390-397 -> :175 | test_cli_tool_loop `turnLimitHoldsWhenTheCallComesFirst` (budgets 1 and 3, `toolCallsExecuted == budget`), `toolUseWithoutBridgeCallLetsNoLaterCallThrough` (:313); tier_gate; Passed | - | no |
| FR-002 a not-yet-shown call is held, the stream still read | bridge_host.cpp:224 | same tests (`calls_held > 0`); Passed | - | no |
| FR-003 a tool use shown after the last turn never counts or runs | cli_tool_loop.cpp:141-192 (`TurnLimit`) | `turnLimitHoldsWhenTheCallComesFirst` budget 1 and 3 against the API loop (`sameLoopFields`); Passed | - | no |
| FR-004 never served after the program ended; a call held to the wall-clock limit never runs, record `stop` `timeout` (`cli.timeout`) | cli_tool_loop.cpp:281-297 (no service after the end), :285 and :420-422 (timeout) | `heldCallNeverRunsAfterTheProgramEnded` (:335); Passed. No test holds a call until the wall-clock limit and checks `stop` `timeout` / `cli.timeout` with no tool run | "the CLI process passed its wall-clock limit and was stopped" (:422); not checked here | yes: the wall-clock half is not tested |
| FR-005 with `--max-turns` confirmed the bridge is served as before | cli_tool_loop.cpp:390 (hold only when `!ro.listsMaxTurns`) | `turnBudgetHoldsWithoutMaxTurns` (:239, `calls_held == 0` on the max-turns run :267) and the earlier cases; Passed | - | no |
| FR-006 stand-in setting forces the bad order, off by default | bridge_fake_cli.cpp:7, :40, :145; tests/fixtures/mg1212/README.md:15 | used by the four cases above; Passed | - | no |
| FR-007 test for budgets 1 and 3 and a session within budget vs the API loop, `calls_held > 0`; fails without the hold | as FR-001 | `turnLimitHoldsWhenTheCallComesFirst` (:271-310); Passed. The plant p1-hold-lets-everything-through.patch has no recorded run (T015/T016 open; not in C:/GIT/MidiGenesis-tmp/big-gate-1223/work/plants/results.tsv; no plant-run log in mg4119-logs) | - | yes: the "fails without the hold" part is not shown |
| FR-008 record holds `calls_held`; 0 on the max-turns path | cli_tool_loop.cpp:489; contract contracts/order-rule.md:13, :17 | all cases check it (>0 forced, ==0 on max-turns :267); Passed | - | no |
| SC-001 same tool count as the API loop, `calls_held > 0` | as FR-007 | `turnLimitHoldsWhenTheCallComesFirst`; Passed | - | no |
| SC-002 with the hold taken out the test fails | n/a (process) | plant never run (as FR-007) | - | (counted under FR-007) |
| SC-003 existing tool loop tests unchanged | n/a | test_cli_tool_loop (earlier cases), test_cli_bridge_host, test_cli_bridge_server; Passed in gate 2 (T020 unticked) | - | no |
| Amendment 001 faults 1 and 2 | cli_tool_loop.cpp:281-297, :175 | `heldCallNeverRunsAfterTheProgramEnded`, `toolUseWithoutBridgeCallLetsNoLaterCallThrough`; Passed. Plants ss1/ss2 not run (T024 open) | - | (counted under FR-007) |
| Public page | n/a (doc): spec Assumptions record that no guide names the turn limit | n/a | - | no |

## Gaps

1. FR-004: no test holds a call until the run's wall-clock limit and checks that it never runs and the record says `stop` `timeout`
   (`cli.timeout`); only "never served after the program ended" is tested.
2. FR-007 / SC-002: the three planted faults (p1, ss1, ss2) exist as patches but none has a recorded red run (T015, T016, T024 open).

tasks.md got `## Phase 9: Convergence` with T025 for gap 1; gap 2 is covered by the open T015, T016 and T024. Every task box T001-T024 is
unticked although test_cli_tool_loop passed in gate 2. Money: this loop runs paid CLI cells in experiment lanes; gap 1 is about a held
call at the time limit (a call past the turn budget could cost a tool run, not provider spend). No consent, lost work or wrong-notes gap.
