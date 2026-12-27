# Converge (first look, the group 4 builder): MG-1237

Date: 2026-12-24. Commit: 5ae0ef074e (build-4.log; tests in group-logs/g4/test-all-1.log, 87 of 87 passed). Outcome: no gap found at this look. The converge that counts is the outside reader's (group brief 5b).

Entry points (ENTRY): `midigenesis_ws compose` src/cli_ws/ws_cli.cpp:2362 cmdCompose -> :2461 orch::runFullSongWorkflow, and the
MCP song tool src/mcp/tools/song_workspace_tools.cpp:312 -> runFullSongWorkflow -> src/orchestration/full_song_workflow.cpp:867
runParallelBatch (ParallelOptions::contextCheck on by default, include/midigenesis/orchestration/parallel_roles.h:224) ->
src/orchestration/parallel_roles.cpp:390 changesHarmonicContext, :509-546 context_stale, :284-288 digest. T =
tests/workspace/parallel_context/context_stale_check.cpp (core.parallel_role_context_stale, tests/workspace/CMakeLists.txt:412).

| Item | (a) Caller from ENTRY | (b) Gate test (result, log) | Gap |
|---|---|---|---|
| FR-001 harmonic context by role | parallel_roles.cpp:390 | core.parallel_role_context_stale (T ac1, ac2) pass | none |
| FR-002 context bars = footprint bars | parallel_roles.cpp:327 | same, bars 5,6,7,8 (T:139) pass | none |
| FR-003 single-writer merge, plan order | parallel_roles.cpp:509-546 | same, both plan orders (T ac1) pass | none |
| FR-004 outcome conflict, kind context_stale, bars | parallel_roles.cpp:545-546 | same pass | none |
| FR-005 every conflict has a kind | parallel_roles.cpp conflictKind | same; core.parallel_roles_standalone (MG-373) pass | none |
| FR-006 digest covers kind and bars only when stale | parallel_roles.cpp:284 | same (30 runs, equal digests, T:100-124) pass | none |
| FR-007 check can be switched off | ParallelOptions::contextCheck | same, planted case (T:148-155) pass | none |
| FR-008 nothing new sent | reads computed results only | same (work functions, no provider) | none |
| SC-001..SC-004 | as FR-002, FR-007 | core.parallel_role_context_stale, core.parallel_roles_standalone pass | none |

Plants: planted-1237-context-bars-dropped.patch, planted-1237-stale-merged-anyway.patch (red logs in
C:/GIT/MidiGenesis-tmp/spec-handover/1237-plants-run-2026-12-24/): planted-1237-context-bars-dropped (B01) and planted-1237-stale-merged-anyway (B02b) each fail core.parallel_role_context_stale.
