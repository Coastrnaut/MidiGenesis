# Tasks: A save's check does not grow with the song's history (MG-4113)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/write-check.md, quickstart.md
**Tests**: requested (FR-007: the person's way through `midigenesis_ws studio` and `health`, one planted fault). No build
on this branch until the lead assigns one.

## Phase 1: Setup

- [X] T001 Confirm the fault at src/cli_ws/studio_host.cpp:172 and the verified reads at src/workspace_qt/sqlite_store.cpp:187 and :211 (research R1, R2)

## Phase 2: Tests first (the person's way)

- [X] T002 Write tests/workspace_qt/test_mg4113_save_check.cpp: helpers make a song folder with N versions (SqliteWorkspaceStore + WorkspaceService::create, then `DocumentBridge::edit` N-1 times on a one-track song, closed afterwards), damage one version's stored score (one changed byte through the test's own QSqlDatabase connection), hash the database files, and run `mg::wscli::run` in-process for `studio edit apply --ops FILE --project DIR --json` (one transpose of the first note) and `health DIR --json`
- [X] T003 [US1] Slot `checkDoesNotGrow`: songs of 1 and 200 versions; the studio write is stored on both (exit 0, history + 1); `checkWriteScope` on each folder: no problems, N200 <= 1.2 x N1 (reported with qInfo)
- [X] T004 [US2] Slot `damagedOlderStillNamed`: 3 versions, the oldest edited version damaged; `health --json` exits 5 and its problems name the damaged object; the studio write builds on the intact newest version and is stored
- [X] T005 [US3] Slot `damagedNewestRefused`: 3 versions, the newest damaged; the studio write exits 5 with `ws.health.corrupt` and a message containing "first problem"; the database bytes are unchanged
- [X] T006 Register backlog.mg4113.ac01_check_does_not_grow, ac02_damaged_older_still_named and ac03_damaged_newest_refused in tests/workspace_cli.cmake (mg_add_qtest test_mg4113_save_check linked to mg_ws_cli; offscreen environment, timeout 300)

## Phase 3: User Story 1 (P1)

- [X] T007 [US1] Add `struct WriteScopeReport { std::vector<std::string> problems; std::size_t objectsRead = 0; std::size_t branchesChecked = 0; };` and `Result<WriteScopeReport> checkWriteScope(WorkspaceStore& store);` to include/midigenesis/workspace/health.h (Qt-free; problem lines "branch <name>: version <id>: <code>: <message>")
- [X] T008 [US1] Implement `checkWriteScope` in src/workspace/health.cpp: one reader; `branches()`; for each branch with a head: `revision(head)` (+1), the envelope blob with kind Envelope (+1), `decodeEnvelope` with a lookup that counts each `blobs().get` (+1 each) and remembers the first blob error; a failed read becomes one problem line; an unreadable store returns the error
- [X] T009 [US1] In src/cli_ws/studio_host.cpp `openStudioProject` write path, replace `integrityProblems()` with `checkWriteScope(*hold->opened.store)`; problems go to `guard->setIntegrity(IntegrityState::Problems, problems)` before `recheck`; an error maps to IntegrityState::Unknown

## Phase 4: User Story 3 (P1)

- [X] T010 [US3] In the same place, append "; first problem: <first line>" to the refusal message when the write check found problems (data-model, contract)

## Phase 5: User Story 2 (P1)

- [X] T011 [US2] No code: the whole-history report stays at `health` (src/cli_ws/ws_cli.cpp:921), backup (src/workspace/backup.cpp:143) and the studio opening (MG-4049 `checkSongFile`); T004 shows `health` still names the damage

## Phase 6: Polish

- [X] T012 Planted fault (scratch patch, not committed): with `MG_PLANT_MG4113` set, `checkWriteScope` also runs `store.integrityProblems()`, adds its problems and counts every stored object; ac01 and ac02 must fail
- [X] T013 Build `mg_qt_tests` test_mg4113_save_check and `midigenesis_ws` (when the lead assigns the build) and run `^backlog\.mg4113\.`, `^test_ws_cli$`, `^test_fault_corruption$`, `^cli\.r6_studio_edit$`, `^core\.workspace_health` and `^governance\.(interface_index|r6_test_honesty)$`

## Dependencies

T001 → T002..T006 (tests first) → T007 → T008 → T009 → T010; T011 is a record only; T012, T013 last. US1 carries
the code; US3 adds the message; US2 is met by existing code plus MG-4049.

## Implementation strategy

MVP is US1 (the bounded write check in place of the whole-history report); US3's message and US2's record complete it.
