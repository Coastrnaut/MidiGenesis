# Converge: MG-4384 (by reading, 2026-12-23, tip b285666e9d)

Gate 1 (336579c95f, 4,764 of 4,764 passed) ran the six tests named below, backlog.mg_4384.* #738-743, all green. So "not run"
in the Gap column now stands only for the red and planted runs of T018 and SC-005, which are not logged yet. Lines are at b285666e9d.

| Item | Code | Test | Gap |
|---|---|---|---|
| FR-001 same check at start | src/workspace_qt/write_check.cpp:51 (integrity + MG-4050 history, lines named as MG-4114); src/cli_ws/mcp_main.cpp:204-217; ws_cli.cpp:999-1000 uses the same function | ac01_propose_refused, ac01_merge_refused | not run |
| FR-002 refuse every write-class tool, same words + "Nothing was run." | src/mcp/protocol/server.cpp:360-375 | ac01_propose_refused (song.propose, song.compose_draft), ac01_merge_refused (song.merge, song.promote) | not run; mgl.compile_candidate / chart.patch covered by the class rule, no own test |
| FR-003 recheck before each write | mcp_main.cpp:238 (songWriteCheck = runCheck) | fr003_recheck_before_write | not run |
| FR-004 reading works | server.cpp:360 (read class not checked) | ac02_reading_names_damage (info, read, history, export) | not run |
| FR-005 song.info and start-up line name it | song_workspace_tools.cpp:95, 348; mcp_main.cpp:255 | ac02 (with and without a grant); ac01 tests check the line for both grants | not run |
| FR-006 database bytes unchanged | guard refuses store writes (mcp_main.cpp:217) | ac01 tests and ac02: SHA-256 of workspace.sqlite | not run |
| FR-007 intact song unchanged | server.cpp:362 only on a failed check | fr007_undamaged_unchanged | not run |
| FR-008 midigenesis_ws's words, no raw bytes or note content | write_check.cpp:42-49 | equality with midigenesis_ws (ac01, fr001_history) | not run; FR-008 reworded (T022) |
| SC-001 no stored change through MCP | as FR-002, FR-006 | ac01 tests | not run |
| SC-002 same code and words, 2 of 2 grants | as FR-002 | ac01_propose_refused, ac01_merge_refused vs `midigenesis_ws merge --apply` | not run; wording "midigenesis_ws command" means a writing command (F5) |
| SC-003 reading tools answer, info names damage | as FR-004, FR-005 | ac02_reading_names_damage | not run |
| SC-004 database byte-identical | as FR-006 | ac01, ac02 | not run |
| SC-005 a planted fault per scenario | spec-handover/planted-4384-{no-start-check,reading-refused,no-recheck}.patch | T008, T012, T014 | not run |
| US1/AC1 propose refused | server.cpp:360-375 | ac01_propose_refused (tests/mcp/mcp_damaged_song_test.cpp:224) | not run |
| US1/AC2 merge/promote refused | same | ac01_merge_refused (tests/mcp/mcp_damaged_song_test.cpp:247) | not run |
| US1/AC3 start-up line | mcp_main.cpp:255 | tests/mcp/mcp_damaged_song_test.cpp:241, tests/mcp/mcp_damaged_song_test.cpp:274 | not run |
| US1/AC4 planted fault fails the test | planted-4384-no-start-check | T008 | not run |
| US2/AC1 song.info names it | song_workspace_tools.cpp:95 | ac02 (tests/mcp/mcp_damaged_song_test.cpp:280) | not run |
| US2/AC2 read, history, export answer | server.cpp:360 | ac02 (tests/mcp/mcp_damaged_song_test.cpp:302-307) | not run; export is checked through its own refusal (no approved candidate in the fixture) |
| US2/AC3 intact song as before | server.cpp:362 | fr007 (tests/mcp/mcp_damaged_song_test.cpp:336) | not run |
| Edge: history damage through MCP (after T019) | write_check.cpp:34 | fr001_history_damage_refused (T021; plant spec-handover/planted-4050-guard-joint.patch) | not run |
| Edge: unknown integrity, low space | HealthGuardedStore::recheck | none through MCP | C1, left to the reader (F4) |

Findings: F1 not run (all rows, HIGH); F6 no MCP test with history damage (MEDIUM); F2 FR-008 wording against the
MG-4114 words (MEDIUM); F3 the full history check now runs before every write-class call (LOW, cost to measure);
F4 unknown/low space untested through MCP (LOW); F5 SC-002 wording (LOW).
F7 (after the merge of integ dce9a6d01d, by reading): the write-class rule (server.cpp:360) also refuses, on a damaged song
started with a grant, the in-memory candidate tools and MG-3953's session tools (workspace.open_session and the others of
class candidate_write, workspace_tools.cpp:339-424), which store nothing in the song; song.read, song.history and song.export
still answer. Conservative and as worded in FR-002, but a reader decides whether those tools should stay open (LOW).
Decided (lead, 2026-12-23): right, the stricter rule stays; docs/mcp/README.md says it in one sentence.
F8 (by reading): MG-4036 refuses every request when a branch head cannot be read (mcp_main.cpp:308-311); the tests damage
only the older version's score object, so the head stays readable and the MG-4384 refusal is the one seen (LOW, to confirm
in the run).
