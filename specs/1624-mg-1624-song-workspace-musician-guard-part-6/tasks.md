# Tasks: MG-1624 rescuing a song into one file says what is left behind

**CTest regex**: `^(backlog\.cap_0225\.ac06_rescue_warns_what_is_lost|test_mg1624_window_note|workspace\.rescue_procedure)$`
**Area regex**: `^(backlog\.cap_0225|workspace\.rescue_procedure|core\.workspace_|cli\.)`

**Planted faults** (patches; run only with the owner's yes; each must make the named test fail):
- `planted-no-note`: `cmdExport` skips the note -> workspace.rescue_procedure finds no `not_kept`.
- `planted-double-count`: count history entries per branch without de-duplication -> other_versions is 5, not 3.
- `planted-silent-empty`: empty text when all counts are 0 -> scenario 3 fails.
- `planted-archive-note`: the archive export also carries the note -> workspace.rescue_procedure fails.
- `planted-sure`: a damaged draft leaves `complete` true -> scenario 7 fails.
- `planted-window`: `saveProjectAs` drops the note -> the window test fails.
- `planted-recovery-copy`: `saveRecoveryCopyInteractive` drops the note -> the window test fails.

## Phase 1: Tests first

- [ ] T001 [US1] Create tests/core_standalone/rescue_note_check.cpp (in memory): 4 versions on main, a draft branch forked from version 2, 1
  pending proposal -> 3, 1, 1; an own version on the draft -> 4; an earlier version exported counts the later ones; one version -> nothing
  found; a saved song text -> 1 saved draft; an applied plan -> none; a damaged draft, also under a newer empty one -> not sure; 1006
  versions -> 1005; a note that can't be made is said
- [ ] T002 [US1] Register it in tests/workspace/CMakeLists.txt as `backlog.cap_0225.ac06_rescue_warns_what_is_lost`
- [ ] T003 [US1] tests/workspace_qt/mg3070_rescue_procedure.cpp: `not_kept` in `export` (mid, mgproj, json) and in `studio snapshot
  --project`, with the song's real counts; none in the archive export; the json export's bytes equal the stored version
- [ ] T004 [US1] Create tests/gui/test_mg1624_window_note.cpp (offscreen, real song folder): the recovery question's Export and
  Edit > Save Recovery Copy, through the menu command, show one notice with the note; a copy that was not written and a song without a workspace show none

- [ ] T014 [US1] After the outside converge of 2026-12-31, tests first: the copy of a change that could not be stored (another program holds
  the song file) counts the last stored version too; the empty first version alone is no warning. In the core test and in the window test;
  then rescue_note.h, rescue_note.cpp and `rescueNoteText` in src/gui/document.cpp

## Phase 2: User Story 1 - The person knows what a one-file rescue leaves behind (P1)

**Independent test**: planted song with 4 versions on main, 1 draft branch and 1 pending proposal; note counts 3, 1, 1; one-version song
says that nothing was found; archive carries no note.

- [ ] T005 [US1] `StoreReader::checkpointDrafts()` in include/midigenesis/workspace/store.h, src/workspace/store.cpp and
  src/workspace_qt/sqlite_store.cpp
- [ ] T006 [US1] Create include/midigenesis/workspace/rescue_note.h and src/workspace/rescue_note.cpp (data-model.md; texts as in
  contracts/rescue-note.md); Qt-free
- [ ] T007 [US1] src/cli_ws/ws_cli.cpp `cmdExport`: the line on the error stream and `not_kept` in the JSON; `exportWholeSong` unchanged
- [ ] T008 [US1] src/cli/studio/studio_commands.cpp `cmdSnapshot`: `output.not_kept` for a project, and the field in the output schema
- [ ] T009 [US1] src/gui/document.h, src/gui/document.cpp, src/gui/mainwindow.cpp: FR-007
- [ ] T013 [US1] Test in tests/workspace_qt/mg3070_rescue_procedure.cpp, then src/cli/studio/studio_album_export.cpp `cmdExport`: `not_kept`
  for the format mgproj after the file was written, and the field in the output schema

## Phase 3: Polish

- [ ] T010 docs/cli/README.md: the `not_kept` line and field; the generated command catalogue, interface index and test lists renewed
- [ ] T011 Run the CTest regex and the area regex: red on the test commit, green at the tip; planted faults only with the owner's yes
- [ ] T012 The new texts on the list for the owner's yes

## Dependencies

T001-T004 -> T005 -> T006 -> T007, T008, T009, T013 -> T010, T011. MG-1638 (draftReopenReport) comes first.
