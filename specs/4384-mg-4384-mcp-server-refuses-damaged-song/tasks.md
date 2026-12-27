# Tasks: MG-4384 the MCP server refuses to write into a damaged song

**Input**: [plan.md](plan.md), [spec.md](spec.md), [research.md](research.md), [data-model.md](data-model.md),
[contracts/mcp-damaged-song.md](contracts/mcp-damaged-song.md), [quickstart.md](quickstart.md)
**Tests**: required (each acceptance scenario on the person's way, the real server process, each with its planted patch).
Nothing is built or run until the lead's word; boxes are ticked only from logs.

## Phase 1: Setup

- [X] T001 Confirm the fault by reading src/cli_ws/mcp_main.cpp:151-166 (the writer opening without a check) and src/cli_ws/CMakeLists.txt:33 (the server links only mg_mcp and mg_workspace_qt); record it in spec.md Background (done in specify). **Result**: by reading, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): spec.md Background, FR-008, SC-002; docs/cli/README.md:5151, docs/mcp/README.md:297

## Phase 2: Foundational (one check both hosts can reach)

- [X] T002 Add include/midigenesis/workspace_qt/write_check.h and src/workspace_qt/write_check.cpp: `Status ws::recheckBeforeWrite(HealthGuardedStore& guard, SqliteWorkspaceStore& store)`; the store's integrityProblems (error -> unknown, empty -> ok, else problems) then `guard.recheck(state)`, the body `midigenesis_ws` uses on main (ws_cli.cpp:961-965 guardIntegrity, then recheck); add the source to src/workspace_qt/CMakeLists.txt, per FR-001 and research R1. **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4384.ac01_propose_refused #738, ac01_merge_refused #739 passed (write_check.cpp:36) (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T003 Add `std::function<Status()> songWriteCheck` to ServerOptions (include/midigenesis/mcp/server.h) and `std::optional<Error> songSavingStopped` to ToolContext (include/midigenesis/mcp/tool_registry.h); in src/mcp/protocol/server.cpp, after the permission and quota decisions and before the tool runs: for a tool named `song.*` whose side effect is candidate_write or project_mutation, call songWriteCheck when set; on failure audit `denied`, outcome `not_run`, reply an error result with text `<code>: <message>. Nothing was run.`; keep the last result for ctx.songSavingStopped on every call, per FR-002, FR-003 and research R3, R4. **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4384.ac01_propose_refused, fr003_recheck_before_write #741 passed (audit wording corrected to server.cpp:416) (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 3: User Story 1 - a damaged song is not written through MCP (P1)

**Independent test**: backlog.mg_4384.ac01_propose_refused and backlog.mg_4384.ac01_merge_refused.

- [X] T004 [US1] src/cli_ws/mcp_main.cpp, writer path: wrap opened->store in a `ws::HealthGuardedStore` (free space of the folder, the default margin), open the WorkspaceService over the guard, run `ws::recheckBeforeWrite` once before the server starts and set `options.songWriteCheck` to rerun it; the grants are kept as flags but every song-writing call is refused while the check fails, per FR-001, FR-002, FR-006 and clarification 1. **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4384.ac01_propose_refused, ac01_merge_refused passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T005 [US1] src/cli_ws/mcp_main.cpp: the start-up line reads `ready (stdio; song workspace read-only (saving stopped: CODE: message))` when the check fails, unchanged otherwise, per FR-005 and the contract. **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: the start-up line compared in ac01_propose_refused and ac01_merge_refused, unchanged in fr007_undamaged_unchanged #742; passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T006 [P] [US1] tests/mcp/mcp_damaged_song_test.cpp slot `proposeRefused` (backlog.mg_4384.ac01_propose_refused): a song with one version, closed; one changed byte in a stored blob through a separate SQLite connection; `wscli::run({"command", dir, ...})` gives the refusal text after `error: `; the real `midigenesis_ws_mcp --workspace DIR --grant-propose` over stdio: initialize, tools/call song.propose -> isError, text equals that refusal plus ". Nothing was run."; the start-up line on stderr names the code; the database file's SHA-256 is unchanged, per US1/AC1, AC3, FR-008, SC-001, SC-002, SC-004. **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4384.ac01_propose_refused #738 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T007 [P] [US1] Same file, slot `mergeRefused` (backlog.mg_4384.ac01_merge_refused): `--grant-merge main`, song.merge and song.promote refused with the same text, nothing merged, database unchanged, per US1/AC2. **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4384.ac01_merge_refused #739 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [ ] T008 [US1] spec-handover/planted-4384-no-start-check.patch: mcp_main.cpp without the check and without songWriteCheck; ac01_propose_refused and ac01_merge_refused fail, per US1/AC4 and SC-005.

## Phase 4: User Story 2 - reading still works and says so (P1)

**Independent test**: backlog.mg_4384.ac02_reading_names_damage.

- [X] T009 [US2] src/mcp/tools/song_workspace_tools.cpp `info`: when ctx.songSavingStopped is set, the reply adds `"saving_stopped": {"code": ..., "message": ...}`; the output schema allows it; nothing else changes, per FR-005 and the data model. **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4384.ac02_reading_names_damage #740 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T010 [US2] mcp_main.cpp read-only path (no grant): run the integrity check once at start, read-only, so song.info names the damage there too (no guard, no write), per the edge case "no grant". **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4384.ac02_reading_names_damage #740, also without a grant (mcp_damaged_song_test.cpp:311), passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T011 [P] [US2] tests/mcp/mcp_damaged_song_test.cpp slot `readingNamesDamage` (backlog.mg_4384.ac02_reading_names_damage): the planted song with `--grant-propose`: song.info (with saving_stopped), song.read of the newest version and song.history answer as without damage (song.export needs an approval and is not part of this check); without a grant song.info names it too; database unchanged, per US2/AC1, AC2, SC-003. **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4384.ac02_reading_names_damage #740 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [ ] T012 [US2] spec-handover/planted-4384-reading-refused.patch: the server refuses every song.* tool, reading ones included, while the check fails; ac02_reading_names_damage fails, per SC-005.

## Phase 5: Recheck and control

- [X] T013 [P] tests/mcp/mcp_damaged_song_test.cpp slot `recheckBeforeWrite` (backlog.mg_4384.fr003_recheck_before_write): an intact song, the server with --grant-propose, one song.propose kept; the stored blob changed while the server runs (separate connection); the next song.propose is refused with the check's words, per FR-003. **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4384.fr003_recheck_before_write #741 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [ ] T014 spec-handover/planted-4384-no-recheck.patch: songWriteCheck checks only at start (cached result); fr003_recheck_before_write fails, per SC-005.
- [X] T015 [P] tests/mcp/mcp_damaged_song_test.cpp slot `undamagedUnchanged` (backlog.mg_4384.fr007_undamaged_unchanged): an intact song, both grants: propose and merge work as before, no saving_stopped, the start-up line unchanged, per FR-007, US2/AC3. **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4384.fr007_undamaged_unchanged #742 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 6: Polish

- [X] T016 tests/mcp/CMakeLists.txt: program mcp_damaged_song in mg_qt_tests (links mg_core mg_workspace_qt mg_ws_cli Qt6::Test Qt6::Core Qt6::Sql; MG_WS_MCP_EXE; add_dependencies midigenesis_ws_mcp) and the five tests above, beside grant_merge_branch. **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: the six tests registered (tests/mcp/CMakeLists.txt:398) and passed, #738-743 (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T017 docs/cli/README.md and docs/mcp/README.md: the midigenesis_ws_mcp paragraphs says a damaged song opens read-only with the grants and names the refusal and song.info's saving_stopped, per the checklist's public-page item. **Result**: by reading, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): spec.md Background, FR-008, SC-002; docs/cli/README.md:5151, docs/mcp/README.md:297
- [ ] T018 After the lead's word: one build `--target mg_qt_tests midigenesis_ws_mcp midigenesis_ws` (-j 5, build token), `ctest -N` then `^backlog\.mg_4384\.` and the MCP area tests (`^backlog\.cap_0255\.|ws_stdio_flow|ws_host_listing`) through the test pool; the three plants each applied, run and reverted; logs named here.
- [X] T019 MG-4050 merge step (when fix/history-damage reaches main): move the history check (`ws::historyProblems` and the MG-4050 words: first problem, count, ways out) into `ws::recheckBeforeWrite`, make `wscli::recheckForWrite` call it, and rerun ac01_propose_refused (its comparison with `midigenesis_ws command` then covers the history words), per the spec edge case and research R1. **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4384.fr001_history_damage_refused #743 and ac01_propose_refused passed (write_check.cpp:19) (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Dependencies

T002, T003 before T004-T015; T004 before T005, T010; T009 before T011; the tests (T006, T007, T011, T013, T015) after their code and with T016; the plants (T008, T012, T014) after T018's clean run; T019 only at the MG-4050 merge.

## Parallel

T006, T007, T011, T013 and T015 are slots of one file, written together; T002 and T003 touch different libraries [P].

## Strategy

US1 first (the reported fault), US2 next; one build for both after the lead's word. MVP: T002-T008.

## Phase 7: Convergence

- [ ] T020 Run T018 (red on the code without the MCP part, then green, then each planted-4384 patch alone) and give each row of converge.md its log line per SC-005 (partial)
- [X] T021 [P] (written 2026-12-23, not run) Add slot `historyDamageRefused` (backlog.mg_4384.fr001_history_damage_refused) to tests/mcp/mcp_damaged_song_test.cpp: a commit record made unreadable as in the MG-4050 test; song.propose refused with the same words as `midigenesis_ws merge --apply`, per FR-001 after T019 (missing) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.mg_4384.fr001_history_damage_refused #743 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T022 (worded 2026-12-23, for the reader) Word FR-008 for the MG-4050/4114 words (the first problem line names the version, its date and the part; no note content and no raw stored bytes) per FR-008 (partial) **Result**: by reading, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): spec.md Background, FR-008, SC-002; docs/cli/README.md:5151, docs/mcp/README.md:297
- [ ] T023 Measure the check before a write-class call on a song with 200 versions and record the time beside this task per plan: performance (unrequested)
- [X] T024 (worded 2026-12-23, for the reader) Word SC-002: "a writing midigenesis_ws command (the test uses merge --apply)" per SC-002 (partial) **Result**: by reading, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): spec.md Background, FR-008, SC-002; docs/cli/README.md:5151, docs/mcp/README.md:297
- [x] T025 Integrity unknown and low space through MCP: a reader decides whether a test is needed per spec Edge Cases (partial) (ticked 2026-12-26 as a decision of the outside closeout reader, 2026-12-26, section B: no extra test is needed; both cases run through the same ws::recheckBeforeWrite (write_check.cpp) as midigenesis_ws, low space is tested there (test_ws_cli.cpp:868), and an unreadable check leaves the state unknown, which refuses)
