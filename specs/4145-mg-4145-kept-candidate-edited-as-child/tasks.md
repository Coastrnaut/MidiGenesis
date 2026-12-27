# Tasks: A person can edit a kept candidate as a child

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/candidate-edit.md, quickstart.md
**Tests**: required (SC-003: a test on the person's way per place, each with planted faults).

## Phase 1: Setup

- [X] T001 Ask slot 6 (a930828fd382f1d73) again before implement that `CandidateFlow::keepEdit`, `list`, `find`, `resultOf` and `edit::CandidateStore::edit` keep their signatures; record the answer in research.md R1

## Phase 2: Foundational

- [X] T002 A shared details builder in src/cli_ws/ws_cli.cpp and src/gui/candidate_edit_window.cpp (each its own, three lines): `details.tool = "person.edit"`, `details.toolVersion = 1`, `details.parameters = {{"surface", "studio" | "command line"}}`, `details.seed = 0`, source `CandidateSource::Tool`

## Phase 3: User Story 1 - refine in the studio (P1)

**Independent test**: keep one candidate, Edit as child, change a note, Keep as child; compare parent, song and the tab.

- [X] T003 [US1] src/gui/candidate_edit_window.h/.cpp: `CandidateEditWindow` (QWidget, top-level): private StudioDocument loaded with a copy of `flow.resultOf(parent)`, LayeredRollWidget + LayeredRollEditor on it (active track = the first track), buttons "&Keep as child" and "&Close" with accessible names, a status line; title "Edit kept candidate N as a child"; Keep calls `flow.keepEdit(parent, doc.comp(), details, CandidateSource::Tool)`; success: status `Kept candidate <id12> as a child of <id12>.` and signal `childKept(id)`; refusal: status `Not kept (CODE): words`, notes left as they are
- [X] T004 [US1] src/gui/candidate_flow_panel.h/.cpp: button "Edit as ch&ild..." (I: E is the Edit menu's letter) (accessible name), enabled for a readable, non-legacy kept candidate on a writable song, tooltip names the reason otherwise (damaged: MG-4186's words; legacy; read-only); opens one window (raises it if it is for the same candidate; mnemonic "&Edit as child..." because C is Confirm apply's; for another one, the status names the open window's candidate and nothing opens); on `childKept` the panel refills; a child's row tooltip says "child of kept candidate N" (C1)
- [X] T005 [P] [US1] tests/gui/test_candidate_edit_child.cpp (mg_studio_tests): slots `studioChild` (child listed, names parent, parent record and notes and song head unchanged) and `studioLocksScope` (a locked-note change and an out-of-scope change refused with the store's code, nothing kept), plus the three accessible names and mnemonics (U1) and the button off on a damaged row (U2, MG-4186's plant helper); registered backlog.mg_4145.ac01_studio_child and backlog.mg_4145.ac02_studio_locks_scope in tests/qt/CMakeLists.txt

## Phase 4: User Story 2 - refine on the command line (P2)

- [X] T006 [US2] src/cli_ws/ws_cli.cpp: option table `{"candidate", {{"id", "from", "branch", "note"}, {"json"}}}`, usage line, dispatch to `cmdCandidate`: positional `edit DIR`; sets `c.dir = DIR`; reads FILE with `compositionFromJson` (else `ws.cli.usage`, exit 2); reimport's write path (`openExistingForWrite`, `guardedStore`, `guardRecheck`, `WorkspaceService::open(guard)`); `CandidateFlow::open(svc, branch)`; refuses a damaged id (`candidate.unknown`, naming MG-4186's words); `keepEdit`; text `kept candidate <child> as a child of <parent> on <branch>; the song was not changed`, JSON `{"ok":true,"child","parent","branch"}`; `candidates` text adds `  child of <parent id12>` to a child's line and JSON a `parent` field (C1)
- [X] T007 [P] [US2] tests/cli/ws_provider/test_mg4145_candidate_edit_cli.cpp (mg_qt_tests): slots `commandLineChild` and `commandLineLocksScope` (as T005 on the command line, plus unchanged file, unknown id, non-JSON file); registered backlog.mg_4145.ac01_command_line_child and backlog.mg_4145.ac02_command_line_locks_scope in tests/cli/CMakeLists.txt

## Phase 5: Polish

- [X] T008 docs/cli/README.md row for `candidate edit`; tests/cli/studio/audit/coverage-map.json `"midigenesis_ws candidate": "legacy:legacy_ws"`
- [X] T009 Build, run `^backlog\.mg_4145\.`, then plant (a) keepEdit not called (b) the window and the command call `keep` with a scoped proposal made from the song head instead of `keepEdit` (no parent scope or locks) (I1); the child tests fail on (a), the lock and scope tests on (b)

## Dependencies

T001 → T002 → (T003 → T004 → T005) and (T006 → T007) → T008 → T009. US1 and US2 touch different files and can go in parallel.

## Strategy

MVP is US2 (the command, smaller) or US1 first by priority; both before T009.

## Phase 6: Convergence

- [X] T010 tests/cli/ws_provider/test_mg4145_candidate_edit_cli.cpp slot `commandLineLockSurfaceBranch` (backlog.mg_4145.fr006_fr008_lock_surface_branch): the child records tool person.edit and surface "command line"; the command is refused with ws.cli.in_use while another session holds the song's lock; `--branch` defaults to main; an unknown branch is refused; nothing kept on a refusal, per FR-006 and FR-008 (partial: only the tool name was asserted, the lock and the branch were not tested). Written 2026-12-23, compiled and run 2026-12-23
- [X] T011 tests/gui/test_candidate_edit_child.cpp: Edit as child is not offered for a legacy candidate or on a read-only song (opened while another session holds the lock), per FR-007 (partial: only the damaged row is tested); written 2026-12-23 as slot `notOfferedLegacyReadOnly` (backlog.mg_4145.fr007_not_offered_legacy_read_only), compiled and run 2026-12-23
- [X] T012 The planted runs of T009 use the patches C:/GIT/MidiGenesis-tmp/spec-handover/planted-4145-no-keepedit.patch and planted-4145-no-scope.patch (no switch in product code, lead 2026-12-23)

## Phase 7: Convergence

- [X] T013 tests/gui/test_candidate_edit_child.cpp slot studioChild: the kept child records tool person.edit and parameter surface "studio" (read through CandidateFlow on the window's song), per FR-006 (partial: only the command-line surface was asserted)
- [X] T014 tests/cli/ws_provider/test_mg4145_candidate_edit_cli.cpp slot commandLineLockSurfaceBranch: `--note TEXT` is kept as the child's note and the JSON reply carries `branch` main, per FR-003 (partial: --note and the branch key were not asserted)

## Phase 8: Second reading (2026-12-23, round3-read-i2.md)

- [X] T015 tests/cli/ws_provider/test_mg4145_candidate_edit_cli.cpp slot commandLineDamagedAndGuard (backlog.mg_4145.us2_ac3_damaged_id_and_guard; the program links Qt6::Sql): `candidate edit --id <damaged kept id>` refused with a candidate code and "nothing was kept", one candidate listed; on a song with MG-4050's planted commit-record damage the write guard refuses `candidate edit` (ws.health.corrupt, the history line), database bytes identical, per US2 scenario 3 and FR-008 (done: passes in spec6-logs/history-damage/hd-r2-ids.log; its guard part fails under planted-4050-history and planted-4050-guard, spec6-logs/history-damage/hd-plantD.log, hd-plantE.log)
- [X] T016 spec.md Edge Cases and Assumptions, plan.md Constraints, checklists/child-edit.md CHK011 and CHK018: name the one rule this feature adds to candidate_flow.cpp keepEdit (a child equal to its parent, candidate.unchanged) and the command line's refusal of a damaged id; the boxes stay for the reader (done in bb10925520: spec.md Edge Cases and Assumptions, plan.md Constraints, CHK011/CHK018 text; boxes open)

## Phase 9: Reader W (2026-12-23, rechecks/read-w-studio.md)

- [X] T017 src/cli_ws/ws_cli.cpp: `candidate export DIR --id ID --out FILE [--branch B] [--overwrite] [--json]` (read-only, the kept candidate's notes as `export --format json` writes a score) and the `candidate edit` refusal `candidate.not_from_candidate` for a file with the song's notes where the candidate changed them; tests/cli/ws_provider/test_mg4145_candidate_edit_cli.cpp slot exportThenEditAndSongFileRefused (backlog.mg_4145.fr003_export_then_edit); planted-4145-song-file-accepted.patch makes it fail, per FR-003 and fault 2 (reader PL, 2026-12-24: plant log spec-handover/MG-4145-plants-run-2026-12-24/planted-4145-song-file-accepted.log: applied, backlog.mg_4145.fr003_export_then_edit and fr003_song_file_every_change fail; baseline-5ad966c6.log 10 of 10 passed)
- [X] T018 src/gui/candidate_edit_window.cpp: the first track of the candidate's scope is active; the status line and every refusal name Alt+Up/Alt+Down and Ctrl+Alt+Z; tests/gui/test_candidate_edit_child.cpp slot secondTrackByKeysAndClicks (backlog.mg_4145.us1_ac1_second_track_keys_and_clicks): a Bass candidate, Edit as child and Keep as child clicked, the note raised with Ctrl+Right and Up in the roll, a Lead edit after Alt+Up refused naming the keys; planted-4145-first-track-active.patch makes it fail, per US1/AC1, FR-002 and fault 3 (reader PL, 2026-12-24: plant log spec-handover/MG-4145-plants-run-2026-12-24/planted-4145-first-track-active.log: only backlog.mg_4145.us1_ac1_second_track_keys_and_clicks fails; baseline-5ad966c6.log 10 of 10 passed)
- [X] T019 docs/cli/README.md: rows for `candidate export` and `candidate edit` in both tables, the way being `candidate export` (not `export --format json`); spec FR-003 and FR-006 (`--note` stored), contract and quickstart step 1 updated, per FR-003 and CHK020 (reader tick01, 2026-12-24: docs/cli/README.md:3423-3424, :4819-4820; spec.md:103-113; contracts/candidate-edit.md:4; quickstart.md:5)

## Phase 10: Reader II (2026-12-23, read-ii-studio.md)

- [X] T020 src/cli_ws/ws_cli.cpp songNotesWhereCandidateChanged: a candidate that only removes notes, or changes only controllers or bends, is told from the song's file; tests/cli/ws_provider/test_mg4145_candidate_edit_cli.cpp slot songFileRefusedForEveryChange (backlog.mg_4145.fr003_song_file_every_change), per FR-003 and CHK014 (reader tick01, 2026-12-24: src/cli_ws/ws_cli.cpp:1367; backlog.mg_4145.fr003_song_file_every_change Passed)
- [X] T021 src/generators/candidate_record.cpp CandidateStore::edit: a child of a kept AI edit keeps its controllers, bends and chart text; tests/core_standalone/candidate_record_check.cpp keepsEveryChange, per FR-002 (reader tick01, 2026-12-24: src/generators/candidate_record.cpp:210; candidate_record_check.cpp:412, :449-461; core.candidate_records Passed)
- [X] T022 src/cli_ws/ws_cli.cpp: the refusal of a file that is not JSON names `candidate export`; slot commandLineLocksScope, per FR-003 (reader tick01, 2026-12-24: src/cli_ws/ws_cli.cpp:1444; test_mg4145_candidate_edit_cli.cpp:320; backlog.mg_4145.ac02_command_line_locks_scope Passed)
- [X] T023 spec.md US2 scenario 1 and FR-003 (CHK006, CHK014), contract, quickstart, docs/cli/README.md row of `candidate edit` (reader tick01, 2026-12-24: spec.md:63, :82, :103-108; contracts/candidate-edit.md:18; quickstart.md:5; docs/cli/README.md:4820)
