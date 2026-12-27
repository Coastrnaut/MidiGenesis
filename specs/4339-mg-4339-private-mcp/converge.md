# Outside converge: MG-4339
Date: 2026-12-24. Commit: fc642405e1. Batch: batch-03 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: converged
Skill result: converged
This replaces the author's earlier converge.md; that one stays in Git history.

Read only, no build or run. Entry points: the song server `midigenesis_ws_mcp` (src/cli_ws/mcp_main.cpp:351 binds the song workspace, :378 McpServer)
and the file server `midigenesis_mcp` (src/mcp/main.cpp:221). Both answer through McpServer::handle (src/mcp/protocol/server.cpp:215 tools/call → toolsCall :320;
:228 resources/read). Tests: private.route.r12_song, private.route.r12_song_states, private.route.r12_files (labels private, tier_gate), all Passed in gate 2;
they run the real server programs over stdio (tests/private_marks.cmake:103-114, tests/mcp/private_marks_mcp_check.cpp).

| Req | Entry point and caller chain (file:line) | Reached | Gate test (labels) | Gate result | User-visible promise | Promise tested by | Gap |
|-----|------|-----|-----|-----|-----|-----|-----|
| FR-001 | tools/call → toolsCall server.cpp:342-352 → refusedAsPrivate :298-304 → songWorkspace->presentPrivateMarks() read at every call; resources/read :228-240 (session pages) | yes | private.route.r12_song (mark set during the connection, then every listed tool and resource), private.route.r12_song_states (whole-song mark, unreadable marks) | Passed | "private.refused: This isn't available for this song." | r12_song `refused()` (check.cpp:75, :133-140) | - |
| FR-002 | file server: list skips marked files (src/mcp/workspace.cpp:200), open refuses (:233-234), a session holding a marked file is refused (:167-174 → server.cpp:302) | yes | private.route.r12_files | Passed | same sentence | r12_files (:192, :217) | - |
| FR-003 | one code/sentence ai::kPrivateRefusedCode / kPrivateRefusedText (include/midigenesis/ai/private_gate.h:62); tool answer server.cpp:306-313, resource error :236-238; checked before capabilities and argument checks (:342-352) | yes | r12_song, r12_song_states, r12_files | Passed | "This isn't available for this song." | all three (exact text) | - |
| FR-004 | allow-list toolHoldsNoSong server.cpp:292-296 (8 tools); every other tool counts as holding the song; workspace.list_projects counts as holding it on the song server (:345) | yes | r12_song (loops over the server's own tools/list, :136-140, with the allow-list written out in the test :32-33) | Passed | - | - | - |
| FR-005 | audit entry decision "private" (server.cpp:347-349) and the log line "refused <tool> (<real reason>)" on the server's stderr (:350, :234) | yes | r12_song (stderr holds "private.part" and no canary, check.cpp:151-152) | Passed | log "refused song.read (private.part)" | r12_song | - (the record is the server's stderr log and the in-memory audit; nothing persisted, as the plan asks) |
| FR-006 | without a mark refusedAsPrivate returns nullopt and the call goes on unchanged | yes | r12_song (song.read, history, list/open before the mark and after it is removed :120-131, :154-155); the MCP suite (e.g. mcp.tool_catalog_current) | Passed | - | - | - |
| SC-001 | as FR-001, FR-004 | yes | r12_song (every tool of tools/list and every resource of resources/list; canary search pc::foundIn :146-149) | Passed | - | - | - |
| SC-002 | as FR-001 (marks read at every call) | yes | r12_song (mark set through a second connection, next call refused :132-135) | Passed | - | - | - |
| SC-003 | planted fault "one tool left out" | n/a (process: planted-fault check of the test, outside the gate) | - | - | - | - | - (T008 open: no log of the planted run recorded) |

## Gaps
None. Notes: every task box (T001..T009) is still open although the code and its gate tests exist and passed; prompts/get is not checked by the test
(the spec names tools and resources only, and prompts hold no song).
