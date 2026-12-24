# MG-2141 converge, first look (group 2, 2026-12-23, code copy at 3053a00cd3; speckit-converge through the Skill)

Outcome: tasks_appended (T006, the Debug run). The converge that counts runs after the final merge of main (brief 5b).
Path from the entry point: `midigenesis_ws studio toolsafety fuzz --tools ... --json` (catalogue row
src/mcp/studio/studio_toolsafety_fuzz.cpp:1020) -> the fuzz's independent judgement src/mcp/studio/studio_toolsafety_oracle.cpp
`value()` :289 refuses the 301st open list or object (kOracleMaxDepth, src/cli/studio/studio_toolsafety.h:144).

| Item | Entry point, input | Visible result | Stored | Code | Registered test |
|---|---|---|---|---|---|
| FR-001, US1/AC2-3, edges | argument text of 90,000 lists, objects, unclosed lists | refused, the program goes on | nothing | oracle.cpp:289 | backlog.cap_0514b.ac01_tool_safety_fuzz_bounded_depth (tests/r6/toolsafety/fuzz/fuzz.cmake:14; core-step row) |
| FR-002, US2/AC1-2 | 300 and 301 levels | read / refused | nothing | oracle.cpp:289 | same |
| FR-003, US1/AC1 | `studio toolsafety fuzz` over all tools | outcome pass, every tool got a deep input, none ran | the run's summary file | studio_toolsafety_fuzz.cpp | same, and cli.r6_toolsafety_fuzz through midigenesis_ws |
| FR-004, US1/AC4 | a tool call with 90,000 levels | not run, no stop (MCP reader stops at 64) | nothing | MCP reader limit | same |
| FR-005, SC-003, US2/AC3 | recorded summary | byte-identical | - | - | cli.r6_toolsafety_fuzz, governance.r6_fuzz_oracle_selftest, core.r6_schema_fuzz |
| SC-001 Release | the fuzz run | 0 stops | - | - | as above (run after the build) |
| SC-001 Debug, ledger AC-2 | the same on Debug | not yet run | - | - | GAP: T006 (the lead's Debug build) |
| SC-002 | the former limit put back | the new test fails | - | plant C:/GIT/MidiGenesis-tmp/spec-handover/planted-2141-former-limit.patch | same |

Open: T006; `ctest -N` names and labels in the build of the final commit. MG-2141 is on the brief's do-not-claim-done list.
