# Outside converge: MG-2672
Date: 2026-12-24. Commit: fc642405e1. Batch: batch-03 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (1)
Skill result: tasks_appended (Phase 5, T010..T010)

Entry chains used below:
- (W) write: `midigenesis_ws compose` src/cli_ws/ws_cli.cpp:2362 `cmdCompose` -> :2461 `orch::runFullSongWorkflow`
  (also MCP src/mcp/tools/song_workspace_tools.cpp:312) -> src/orchestration/full_song_workflow.cpp:956
  `DurableCritiqueLoop::run` (src/orchestration/durable_critique.cpp:440) -> :530 `roundCitation` (:632-641) -> record
  stored through `citationToJson` (:35-51).
- (R) read: studio Agent findings panel src/gui/agent_findings_panel.cpp:88 -> `orch::buildFindingsView`
  src/orchestration/agent_findings.cpp:300 -> critique-round branch :395-436 (located copied :414, explanation :421,
  no target :429-435) -> `NavigationTarget::text` :186 / source text :252-253.
Gate tests: `backlog.r8_399.ac01` (tier_gate, Passed; tests/workspace/CMakeLists.txt:302-303, source
tests/core_standalone/mg2672_unlocated_critique_check.cpp), `core.durable_critique_standalone` (tier_gate, Passed),
`core.agent_findings` (tier_gate, Passed), `test_agent_findings_panel` (tier_gate, Passed).

| Req | Entry point and caller chain (file:line) | Reached | Gate test (labels) | Gate result | User-visible promise | Promise tested by | Gap |
|-----|------|-----|-----|-----|-----|-----|-----|
| FR-001 | (W) durable_critique.cpp:530 -> :632-641 `roundCitation` (missing finding or bar/bars < 1 -> located false) | yes | backlog.r8_399.ac01 (tier_gate) | Passed | none | ac01 (:82-87) missing target and no-bar target | - |
| FR-002 | (W) `citationToJson` :41-46 | yes | backlog.r8_399.ac01 | Passed | none | ac01 (:91 located encodes as before; :98 no bar/bars) | - |
| FR-003 | `citationFromJson` :53-69, read by (R) and loop resume | yes | backlog.r8_399.ac01 | Passed | none | ac01 old record round-trip (:93), stray bar dropped (:105) | - |
| FR-004 | (R) agent_findings.cpp:414-436, :186, :252-253 | yes | backlog.r8_399.ac01; test_agent_findings_panel | Passed; Passed | "not located in the song"; explanation suffix " (not located in the song)" (agent_findings.cpp:421) | ac01 (:144-146) checks both texts and no "bars " in source text; panel display not separately tested (GUI split per spec) | - |
| FR-005 | `verifyFindingCitation` :643-645 and `verifyToolCitation` :660-661; callers: reviewer_dashboard.cpp:321 inside `verifyDashboardFindings` (:318), which has no caller in src/; `verifyToolCitation` has none | not reached | backlog.r8_399.ac01 | Passed | message "the citation is not located" | ac01 (:113, :115) on the helpers directly | not reached from a product entry point |
| FR-006 | n/a (process): AC-2 covered by existing MG-701 checks; limitation recorded in spec | n/a | - | - | none | n/a | - |
| FR-007 | n/a (process): no metric, score or registry change in the diff scope; tests use no provider | n/a | core.durable_critique_standalone | Passed | none | n/a | - |
| SC-001 | as FR-001/FR-004; restoring the default bar 1 would fail ac01 (:84) | yes | backlog.r8_399.ac01 | Passed | as FR-004 | ac01 | - |
| SC-002 | existing tests unchanged | yes | core.durable_critique_standalone; core.agent_findings; test_agent_findings_panel | Passed | none | those tests | - |
| SC-003 | as FR-003 | yes | backlog.r8_399.ac01 | Passed | none | ac01 (:93) | - |

## Gaps
1. FR-005: the citation checks that refuse an unlocated citation have no product caller: `verifyDashboardFindings`
   (src/orchestration/reviewer_dashboard.cpp:318) is never called in src/, and `verifyToolCitation`
   (src/orchestration/durable_critique.cpp:660) has no caller. The refusal is proved only on the helpers. Task T010. No money, privacy, lost-work or wrong-notes flag
