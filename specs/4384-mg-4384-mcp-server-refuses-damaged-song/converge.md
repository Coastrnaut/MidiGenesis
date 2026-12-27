# Outside converge: MG-4384 (MCP server refuses a damaged song)
Date: 2026-12-24. Commit: fc642405e1 (gate 2, MG-1807 run 20261224T082002Z). Batch: batch-02 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (1)
The real `midigenesis_ws_mcp` runs the same check as `midigenesis_ws` at start and before every write-class tool, refuses with the same text, keeps reading open and leaves the database unchanged; six registered tests passed in the gate. Missing: SC-005's planted faults were never run (T008, T012, T014, T020 are still open), so no log and no gate test shows that the tests fail when a fault is put back.

Entry point: the program `midigenesis_ws_mcp --workspace DIR [--grant-propose | --grant-merge BRANCH]` (src/cli_ws/CMakeLists.txt:29, `main` src/cli_ws/mcp_main.cpp:96; grants parsed :137-151). Check: mcp_main.cpp:213-233 (`runCheck` -> `ws::recheckBeforeWrite` src/workspace_qt/write_check.cpp:39, the same function `midigenesis_ws` uses, src/cli_ws/ws_cli.cpp:1100), run once at :234 and set as `options.songWriteCheck` :361. Every tools/call: src/mcp/protocol/server.cpp:412-423. Tests: tests/mcp/mcp_damaged_song_test.cpp (T below), registered tests/mcp/CMakeLists.txt:398-407; all labelled tier_gate; each also needs its "OK <word>" line (PASS_REGULAR_EXPRESSION :406).

| Item | (a) Caller from a product entry point | (b) Gate test (labels, result) | (c) Promise texts, checked by | Gap |
|---|---|---|---|---|
| FR-001 | mcp_main.cpp:234 `runCheck()` before the server starts; write_check.cpp:11-24 (integrity, history MG-4050, named lines MG-4114) | backlog.mg_4384.ac01_propose_refused, backlog.mg_4384.fr001_history_damage_refused (tier_gate, Passed); T:259, T:348-353 | none of its own | none |
| FR-002 | server.cpp:412 (side effect CandidateWrite or ProjectMutation) -> :414 `songWriteCheck` -> error reply :423 | ac01_propose_refused (song.propose, song.compose_draft T:258-261), ac01_merge_refused (song.merge, song.promote T:286-294) Passed | "CODE: words. Nothing was run." server.cpp:423; checked T:259, T:261, T:287, T:293 | none |
| FR-003 | `songWriteCheck` = `runCheck` reruns `recheckBeforeWrite` at every write call (mcp_main.cpp:361, server.cpp:414) | backlog.mg_4384.fr003_recheck_before_write (Passed); T:369-373 | as FR-002, T:373 | none |
| FR-004 | read-class tools skip the check (server.cpp:412 only for write classes); read-only path mcp_main.cpp:227-230 | backlog.mg_4384.ac02_reading_names_damage (Passed); song.info T:315, song.read T:320-321, song.history T:323, song.export not refused by the check T:330, with and without a grant T:311-313 | none | none |
| FR-005 | song.info adds `saving_stopped` src/mcp/tools/song_workspace_tools.cpp:93-97 from `ctx.songSavingStopped` (server.cpp:437); start-up line mcp_main.cpp:379-380 | ac02_reading_names_damage (T:317-318), ac01_propose_refused and ac01_merge_refused (start-up line T:263, T:296), fr007_undamaged_unchanged (nothing new T:387, T:391) Passed | "ready (stdio; song workspace read-only (saving stopped: CODE: words))" mcp_main.cpp:380; checked T:263, T:296; docs/cli/README.md:5166 and docs/mcp/README.md:297-300 not checked by a test | none (guide text untested, not a requirement) |
| FR-006 | the writer's service runs over `HealthGuardedStore` (mcp_main.cpp:215-221, :235), which refuses store writes while the check fails | ac01_propose_refused, ac01_merge_refused, ac02_reading_names_damage, fr001_history_damage_refused (Passed): database SHA-256 unchanged T:264, T:297, T:334, T:355 | none | none |
| FR-007 | same path with a passing check: start-up line mcp_main.cpp:382-383 unchanged | backlog.mg_4384.fr007_undamaged_unchanged (Passed); T:387-391 (propose works, both grants) | "writer, proposals granted" checked T:391 | none |
| FR-008 | shared words in write_check.cpp:26-35, used by both programs (ws_cli.cpp:1099-1100) | ac01_propose_refused, ac01_merge_refused, fr001_history_damage_refused (Passed): MCP text equals `midigenesis_ws merge --apply` output (`wsRefusal` T:145-148; T:259, T:287, T:353) | words as above; equality checked; "no note content, no raw bytes" relies on the shared MG-4050/MG-4114 words, not checked here | none |
| SC-001 | as FR-002/FR-006 | ac01_propose_refused, ac01_merge_refused (Passed); head unchanged T:294, bytes T:264, T:297 | as FR-002 | none |
| SC-002 | as FR-008 | ac01_propose_refused, ac01_merge_refused (Passed); T:259, T:287 | as FR-002 | none |
| SC-003 | as FR-004/FR-005 | ac02_reading_names_damage (Passed); T:315-330 | `saving_stopped` T:317-318 | none |
| SC-004 | as FR-006 | four tests above (Passed); T:264, T:297, T:334, T:355 | none | none |
| SC-005 | planted-fault patches planted-4384-no-start-check, -reading-refused, -no-recheck (spec-handover) | none: the plants were never run (tasks T008, T012, T014, T020 open); the gate runs only the code without faults | n/a | not in the gate and no log |

## Gaps
- SC-005: the three planted faults have not been run; no evidence that the tests fail with a fault put back (already open as T008, T012, T014, T020, so no new task was appended).

Note (no gap): docs/mcp/README.md:299-300 says tools that change only a copy in memory (candidate and session tools) are refused too on a damaged song; the spec only asks for song-writing tools to be refused and read-class tools to work, so this is wider than asked but does not break an FR.
