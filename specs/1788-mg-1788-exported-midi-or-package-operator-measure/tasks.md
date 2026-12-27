# Tasks: One folder rule for every export command (MG-1788)

**Input**: specs/1788-mg-1788-exported-midi-or-package-operator-measure/ (plan.md, spec.md, research.md, data-model.md, contracts/folder-rule.md)

**Feature CTest regex**: `^backlog\.cap_0301\.ac01_export_folder_rules_aligned$`; touched areas:
`^backlog\.mg3524\.|^core\.r6_studio_(export_manifest|album)$|^cli\.studio\.album_|^cli\.ws_|^backlog\.cap_017[0-9]\.|^cli\.r6_validity|^cli\.midi_export\.creates_folders$`
plus `ctest --preset agent-ninja-product` (tests/ and CMake files change).

**Planted faults** (existing seams, no new product switch): `ws-export-unknown-revision` (`midigenesis_ws export --revision
no-such-revision` into a missing folder; the refusal comes after the folders are made) and `studio-export-output-save`
(`host.exportFaults.outputSave = SaveStep::Write` for each studio command). Each must leave 0 created folders.

**Split**: this is MG-1788a (about 3 h). MG-1788b, the older `midigenesis` CLI export commands, is proposed separately (spec §Notes).

## Phase 1: Setup

- [ ] T001 Move `missingFolders` and `MadeFolders` from src/export/production_midi.cpp:851-878 into include/midigenesis/core/paths.h (namespace mg, inline, Qt-free), add `Status makeFolders(MadeFolders& made, const std::vector<std::filesystem::path>& missing)` that creates them outermost first and records each; production_midi.cpp uses the moved helpers with no behaviour change

## Phase 2: Foundational

- [ ] T002 Run `^cli\.midi_export\.creates_folders$|^backlog\.cap_017[0-9]\.` (MG-1520 folder creation and production export tests) to prove the move changed nothing

## Phase 3: User Story 1 - Export into a missing folder (P1)

**Independent test**: each of the 5 commands writes into a missing two-level folder and exits 0; planted failures leave no folder.

- [ ] T003 [US1] src/cli_ws/ws_cli.cpp `cmdExport`: replace the refusal at line 581 with `missingFolders` + `makeFolders` (failure: `ws.cli.io`, exit 3, nothing left) placed after the inside-workspace and exists checks; keep the `MadeFolders` guard until `writeTextAtomic` (and `exportWholeSong` for archives) succeeds, then `keep = true`
- [ ] T004 [US1] src/cli_ws/ws_cli.cpp album export (line 1630): the same for the target's parent, guard kept until the export folder is complete
- [ ] T005 [US1] src/cli/studio/studio_album_export.cpp `outFolder` (line 107): add `bool create` and return the guard with the path; `cmdExport` (257), `cmdAlbumExport` (1097), `cmdAlbumExportLanes` (1190) pass `!inv.dryRun` and create only after the inside-project check and `checkTargets`; studio_album_cues.cpp `outFolder` and all other `--out` commands stay unchanged ("the output folder does not exist; create it first")
- [ ] T006 [P] [US1] Create tests/cli/studio/export/export_folder_rules_check.cpp (Qt-free, Host as export_take_check.cpp): per studio command (a) missing two-level `--out` writes, exit 0; (c) planted `studio-export-output-save` leaves no created folder; `--dry-run` creates nothing; `studio validity metamorphic --out <missing>` still exits 3 `studio.io.output`; prints `export_folder_rules_check: OK studio`
- [ ] T007 [P] [US1] Create tests/cli/export_folder_rules.cmake (first line `cmake_minimum_required(VERSION 3.25)`, inputs `WS`, `CORE_TESTS`, `FIXTURE`, `WORK`): (a) and planted `ws-export-unknown-revision` for `export` and `album export`; then runs `CORE_TESTS export_folder_rules_check studio FIXTURE WORK/studio` and requires its OK line; prints `export_folder_rules: OK`

## Phase 4: User Story 2 - An existing destination is never replaced (P1)

**Independent test**: a second run without `--overwrite` exits 7 with the command's `*.exists` code; sha256 of every first-run file unchanged.

- [ ] T008 [US2] Add case (b) to tests/cli/export_folder_rules.cmake (ws `export`, `album export`: exit 7, `ws.cli.exists`, `file(SHA256)` of every file before and after) and to export_folder_rules_check.cpp (studio: exit 7, `studio.output.exists`; production format refused even with `--overwrite`)
- [ ] T009 [US2] Register tests: tests/core/CMakeLists.txt next to export_take_check (line 1171): `mg_test_program(mg_core_tests export_folder_rules_check cli/studio/export/export_folder_rules_check.cpp)`, link `mg_studio_cli mg_core`, `mg_apply_flags`; tests/cli/CMakeLists.txt inside `if(TARGET midigenesis_ws AND TARGET mg_core_tests)`: `backlog.cap_0301.ac01_export_folder_rules_aligned`, PASS_REGULAR_EXPRESSION `export_folder_rules: OK`, TIMEOUT 600, the same ENVIRONMENT as `cli.ws_export_compact`

## Phase 5: Polish

- [ ] T010 [P] One sentence "missing folders of the destination are created; an existing destination is refused (exit 7) unless --overwrite" in the ws export and album export usage (src/cli_ws/ws_cli.cpp ~181) and the three studio command catalog descriptions (src/cli/studio/studio_album_export.cpp); regenerate tests/resources/generated/reference/cli/command-catalog.md
- [ ] T011 Re-read tests/cli/studio/export/export_take_check.cpp:176,185, tests/cli/studio/album_export/studio_album_export_check.cpp:389,399 and tests/core/r6_archive/archive_replace_check.cpp:213,248,268; change only an assertion that relied on a missing `--out`, and name it in the commit
- [ ] T012 Run the feature regex, the touched-area regex and `agent-ninja-product` through the test token; add the new test to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops it

## Dependencies

T001 before T002-T005; T003-T005 before T007-T009; T006/T007 parallel; T008 after T006-T007; T009 after T008; T010-T012 last.

## Parallel examples

T006 with T007; T010 with T011.

## Implementation strategy

US1 then US2 in one branch (about 3 h); MG-1788b only after the lead allocates it.
