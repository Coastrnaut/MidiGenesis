# Tasks: End-user CLI paths left open by MG-835 (MG-878)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli-paths.md, quickstart.md
**Tests**: requested by the spec (SC-004 names four tests).

## Phase 1: Setup

- [X] T001 Create the test folder tests/cli/ws_paths/ and register `cli.r6_compose_empty_folder` and `cli.r6_migration_note` in tests/cli/CMakeLists.txt (only when `TARGET midigenesis_ws` and `TARGET midigenesis`; env QT_QPA_PLATFORM=offscreen)

## Phase 2: Foundational

- [X] T002 Add `std::string sourceVersion;` ("empty when not recorded") to `LegacyRead` in include/midigenesis/workspace/legacy_import.h and fill it in src/workspace/legacy_import.cpp: project `formatVersion N` from the header line, midi `smf format N` from the parsed SMF; mgl and journal stay empty

## Phase 3: User Story 1 - compose never breaks the folder (P1)

**Independent test**: `cli.r6_compose_empty_folder`

- [X] T003 [US1] Write tests/cli/ws_paths/compose_empty_folder.cmake: compose and `album set` on a missing folder and on an empty folder exit 3 with `ws.cli.not_found` / `ws.cli.not_workspace` and a message naming create; the folder is unchanged (missing stays missing, empty stays empty, a folder with an unrelated file keeps exactly that file); a following `create` exits 0; compose on a created workspace exits 0
- [X] T004 [US1] Add `openExistingForWrite(dir)` in src/cli_ws/ws_cli.cpp (refusal messages per contracts/cli-paths.md) and use it in cmdCompose, openAlbumSession (write), merge/promote and cmdCommand; `create` and `import` keep `openForWrite`
- [X] T005 [US1] docs/cli/README.md: the `midigenesis_ws` section says to run `create` before `compose`, with an MG-878 change note for the exit 3 refusal

## Phase 4: User Story 2 - missing input is I/O (P1)

**Independent test**: `cli.midi_export_missing_input`, `cli.r6_exit_codes_exact`

- [X] T006 [US2] tests/r6/end_user_paths/exit_codes.cmake: pin `midi_export_missing_input` at 3 and replace the MG-835 comment with an MG-878 change note
- [X] T007 [US2] src/cli/main.cpp cmdMidiExport: exit 3 when the read error code starts with `io.`, else 4
- [X] T008 [US2] docs/cli/README.md: midi-export missing input exits 3 (change note); check the R6-061 table (docs/lab) states 3 (R6-061 table = the exit-code table in docs/cli/README.md, already 3 for I/O)

## Phase 5: User Story 3 - every migration is announced (P2)

**Independent test**: `cli.r6_migration_note`

- [X] T009 [US3] Write tests/cli/ws_paths/migration_note.cmake: import a generated .mgproj and .mid (nothing dropped) and a .mgproj with one extra body key and a recomputed contentSha256 (1 item dropped); text output has the exact line per contracts/cli-paths.md; `--json` has `migration` {from_format, from_version (null when not recorded), to_schema, dropped}
- [X] T010 [US3] src/cli_ws/ws_cli.cpp cmdImport: print the migration line after the summary and add the JSON `migration` object (to_schema = kSchemaVersion; dropped = primary plus journal dropped items)
- [X] T011 [US3] docs/cli/README.md: describe the migration note

## Phase 6: Polish

- [X] T012 Add honesty-reasons entries for the two new drivers in tests/r6/end_user_paths/honesty-reasons.json if they use PASS_REGULAR_EXPRESSION (they do not: judged by exit code), else none
- [ ] T013 Build, run the SC-004 ctest line and the existing `cli.ws_` / `cli.r6_album` / import tests; regenerate the command catalog and action audit and confirm they are unchanged or commit them; keep logs in .autonomy/evidence/MG-878/

## Dependencies

T001 -> T003, T009. T002 -> T010. US1, US2, US3 are independent of each other. T013 last.

## Parallel

T003/T006/T009 (different files) can be written together; T004, T007, T010 touch different functions (T004 and T010 the same file, run in order).

## Strategy

MVP is US1 (the folder-breaking bug); US2 and US3 are small and land in the same branch.
