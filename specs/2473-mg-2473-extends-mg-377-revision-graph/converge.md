# Outside converge: MG-2473

- date 2026-12-24
- commit 8d6b3e0d23
- batch groups-1378-g7 (outside converge, decision 446 A3, 5b)
- outcome gaps (1)

A test-only extension (FR-006: no product change). It proves existing behaviour on three product paths:
- "M" merge base: `midigenesis_ws studio branch merge` (src/cli/studio/studio_branch.cpp:323) -> runMergeAction ->
  stageMerge (src/workspace/merge_action.cpp:214) -> stageVersions (src/workspace/selective_merge.cpp:1744) ->
  RevisionGraph::nearestCommonAncestor (:1752; src/workspace/revision_graph.cpp:136). The window's merge uses the same
  merge_action path.
- "T" take comp accept: TakeComp::start/accept (src/workspace/take_comp.cpp:13, :75). grep over src/: no caller outside
  src/workspace/take_comp.cpp (no window action, CLI command or MCP tool starts a take comp).
- "R" restart: studio session controls (src/gui/session_controls_bar.cpp:22) -> orch::SessionControls
  (src/orchestration/session_controls.cpp:330) -> SessionService::recoverAfterRestart (src/orchestration/session_service.cpp:543).
Gate tests (join-r1-product.log, tier_gate, Passed): backlog.mg2473.ac01, ac02, ac03 (tests/core_standalone/
revision_graph_residuals_check.cpp, tests/workspace_versions.cmake); unchanged: core.workspace_revision_graph_standalone
(MG-377), backlog.cap_0223.ac04_comp_takes_then_accept (MG-1611), core.orchestration_tasks (MG-359).

| Item | (a) caller from entry point | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 several nearest ancestors: the one saved last | M | backlog.mg2473.ac01 (real rivals, one-answer control); Passed | n/a | no |
| FR-002 rivals, control and planted earlier-rival rule | test only (by design) | backlog.mg2473.ac01 (planted-earlier-rival differs); Passed | n/a | no |
| FR-003 accepting an auditioned comp adds one version, first parent the comp's start | not reached (TakeComp has no product caller) | backlog.mg2473.ac02; backlog.cap_0223.ac04_comp_takes_then_accept; Passed | n/a | yes (not reached) |
| FR-004 every version rebuilds from storage and matches its hash | the graph check (WorkspaceService::verifyGraph, src/workspace/service.cpp:1150) used by damage context and recovery (src/workspace/damage_context.cpp:146) | backlog.mg2473.ac02 (planted-changed-content caught); Passed | n/a | no |
| FR-005 restart marks running tasks, history unchanged | R | backlog.mg2473.ac03 (planted-missing-base flagged); core.orchestration_tasks; Passed | n/a | no |
| FR-006 no product change, no provider calls | n/a | the three unchanged tests above; Passed | n/a | no |
| SC-001 8 scenarios, 3 of 3 plants caught | as above | backlog.mg2473.ac01..ac03; Passed; plants turned each red (tasks T009) | n/a | no (the comp scenarios count with FR-003) |
| SC-002 0 findings on honest histories | as FR-004 | ac01..ac03; Passed | n/a | no |
| SC-003 MG-377, MG-1611, MG-359 tests unchanged | n/a | core.workspace_revision_graph_standalone, backlog.cap_0223.ac04_comp_takes_then_accept, core.orchestration_tasks; Passed | n/a | no |

## Gaps
1. FR-003 (low): the take comp (MG-1611) is a core class with no product caller, so the comp-version guarantee is proven only
   in core tests. This predates MG-2473 (a test-only feature) and is fixed where MG-1611's window or command is built.
   Task T010 appended.
