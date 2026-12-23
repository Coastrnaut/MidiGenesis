# Tasks: MG-1624 rescuing a song into one file says what is left behind

**CTest regex**: `^backlog\.cap_0225\.ac06_rescue_warns_what_is_lost$`
**Area regex**: `^(backlog\.cap_0225|workspace\.rescue_procedure|core\.workspace_|cli\.)`

**Planted faults** (local, reverted before any commit; each must make the test fail):
- `planted-no-note`: `cmdExport` skips the note -> the CLI step finds no `not_kept`.
- `planted-double-count`: count history entries per branch without de-duplication -> other_versions is 5, not 3.
- `planted-silent-empty`: empty text when all counts are 0 -> scenario 3 fails.
- `planted-archive-note`: the archive export also carries the note -> scenario 4 fails.

## Phase 1: Setup

- [ ] T001 Merge main into the slot branch; re-run `cmake --preset windows-msvc-ninja` (new source file in the globbed src/workspace module);
  build Release with the build token

## Phase 2: User Story 1 - The person knows what a one-file rescue leaves behind (P1)

**Independent test**: planted song with 4 versions on main, 1 draft branch and 1 pending proposal; note counts 3, 1, 1; one-version song
says nothing else is left; archive carries no note.

- [ ] T002 [US1] Create include/midigenesis/workspace/rescue_note.h and src/workspace/rescue_note.cpp: `struct RescueNote{std::size_t
  otherVersions, otherBranches, pendingProposals; std::string text;}`, `Result<RescueNote> rescueNote(WorkspaceService&, const RevisionId&
  exported)` (distinct revision ids over `history(b, kRescueHistoryLimit = 100000)` of every non-archived branch, minus `exported`;
  non-archived branches other than main; `store().read()` then `proposals(ProposalStatus::Pending, 10000)` size), `Json
  rescueNoteJson(const RescueNote&)` -> {other_versions, other_branches, pending_proposals, text}; texts as in
  contracts/rescue-note.md; Qt-free
- [ ] T003 [US1] src/cli_ws/ws_cli.cpp `cmdExport` (554-620): after the successful write of a mid, mgproj or json export, call
  `rescueNote(svc.value(), snap->revision.id)`; print `text` on `c.err`; with `--json` add `j["not_kept"]`; `exportWholeSong` unchanged; stdout
  text line unchanged
- [ ] T004 [US1] src/cli/studio/studio_commands.cpp `cmdSnapshot` (62-104): with `--out`, after `writeOutput` succeeds set
  `j["output"]["not_kept"] = rescueNoteJson(...)`
- [ ] T005 [US1] Create tests/core_standalone/rescue_note_check.cpp (header "MG-1624 backlog.cap_0225.ac06_rescue_warns_what_is_lost";
  MemoryWorkspaceStore): song with 4 versions on main (the creating version included), a draft branch forked from version 2 with no own version, 1
  pending proposal; for the main head: other_versions == 3 (the draft's 2 versions are shared and counted once), other_branches == 1,
  pending_proposals == 1, text contains "only this version" and ".mgarchive"; then 1 own version on the draft: other_versions == 4; fresh song with 1 version: all 0, text says nothing else; earlier version exported:
  other_versions counts the later ones; print `rescue_note_check: OK`
- [ ] T006 [US1] tests/workspace/CMakeLists.txt after line 60: `mg_test_program(mg_core_tests rescue_note_check
  core_standalone/rescue_note_check.cpp)`, `target_link_libraries(... PRIVATE mg_core)`, `mg_apply_flags(...)`, `add_test(NAME
  backlog.cap_0225.ac06_rescue_warns_what_is_lost COMMAND mg_core_tests rescue_note_check)`, `set_tests_properties(... TIMEOUT 300
  PASS_REGULAR_EXPRESSION "rescue_note_check: OK")`; a row in core-step-dropped-tests.tsv only if the gate core filter drops it
- [ ] T007 [US1] tests/workspace_qt/mg3070_rescue_procedure.cpp (rescue step, 196-210): assert the `--json` export result has `not_kept` with
  integer counts and a text; the `.mgarchive` path (if run there) has none; exported bytes still equal the stored version

## Phase 3: Split for the studio window slot (not built here)

- [ ] T008 [US1] (split) src/gui/mainwindow.cpp:164 recovery "Export..." and the "Export song" action: show `rescueNote(...).text` in the dialog
  before the save picker

## Phase 4: Polish

- [ ] T009 Run the CTest regex and the area regex through the test token; apply each planted fault, confirm failure, revert
- [ ] T010 Report

## Dependencies

T001 -> T002 -> T003, T004, T005 -> T006 -> T007 -> T009 -> T010. T008 waits on T002 (studio window slot).

## Strategy

MVP T002-T007, about 2 h. Qt-free core; read-only; offline; no provider, spend or metric rows.
