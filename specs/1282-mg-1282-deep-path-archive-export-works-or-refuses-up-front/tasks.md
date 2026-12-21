# Tasks: Deep-path archive export works or refuses up front (MG-1282)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/archive-path-limit.md, quickstart.md

## Phase 1: Setup

- [X] T001 Write tests/cli/archive_deep_path.cmake (planted project; cases: short path exports; deep target + short TEMP exports with equal manifest entries under a fixed `--clock`; deep target + deep TEMP refuses with `ws.archive.path_too_long`, refusal exit, 0 new entries in target and TEMP; a sweep of working-folder depths across the limit (TEMP equally deep) where every run either exports or refuses with the code, never another failure, including one depth each side of the boundary; non-Windows: all export) printing `archive_deep_path: OK`; register `cli.archive_deep_path` in tests/cli/CMakeLists.txt (Qt builds)

## Phase 2: Foundational

- [X] T002 In src/workspace/archive.cpp fix `stagingDepth` to count the real backup folder name length (backupFolderName, 28 characters) and the -journal/-wal/-shm suffixes; let the studio caller name files it writes beside the archive (`ArchiveRequest::siblings` in include/midigenesis/workspace/archive.h)

## Phase 3: User Story 1 - A deep export is refused before anything is written (P1)

**Independent test**: deep case of `cli.archive_deep_path` refuses with the code and leaves nothing.

- [X] T003 [US1] In exportArchive (src/workspace/archive.cpp) compute the deepest path (target, partial file, staging parent + staging name + depth) before creating anything; when neither staging parent fits, or target/partial reach 259 (Windows only), return `ws.archive.path_too_long` with message "the archive export would write a path of N characters, at or over the Windows limit of 259, below <export folder or temporary folder (TEMP)>; move the project or export to a shorter folder"
- [X] T004 [US1] In src/cli/studio/studio_album_export.cpp include the manifest file beside the archive in the same bound before calling the export
- [X] T005 [US1] Map `ws.archive.path_too_long` to the refusal exit in exitCodeFor (src/cli/studio/studio_core.cpp)

## Phase 4: User Story 2 - Export still works wherever it can (P1)

**Independent test**: short and deep-target/short-TEMP cases export with equal manifest entries.

- [X] T006 [US2] stagingParent uses the same bound so the check and the chosen layout agree (src/workspace/archive.cpp); run existing archive tests (test_workspace_archive, workspace_archive_check, MG-1139 tests) (run 2026-12-21: pass)

## Phase 5: Polish

- [X] T007 Audit row for `cli.archive_deep_path` in tests/test-audit.tsv; run `archive` and `^(governance|docs)\.` tests (AUDIT-02507; run 2026-12-21: the archive tests, governance.r6_studio_cli_reference and governance.r6_cli_reference_complete pass; governance.r6_studio_catalog_docs fails on this branch only because the committed catalogue lacks the --plan-prompt text of MG-3793, regenerated with the batch; the full governance and docs suites run in CI, owner decision 96)

## Phase 6: Review fix - a refused or failed --overwrite keeps the old archive (FR-007)

- [X] T008 Add `platform::replaceFile` (flush, then one replace step) in include/midigenesis/core/platform.h and src/platform/, with the test `core.util_replace_file` (faults at flush and replace, a child killed before the replace) in tests/core/util/file_io_check.cpp (written, not run)
- [X] T009 Add `ArchiveRequest::replace` and the archive SHA-256 to `ArchiveReport` (archive.h, archive.cpp); the studio command no longer removes the old archive first (studio_album_export.cpp)
- [X] T010 Add the `--overwrite` cases to tests/cli/archive_deep_path.cmake and the case of an export with `replace` that fails before the replace step to tests/core_standalone/workspace_archive_check.cpp (written, not run; the failed replace itself is T014)
- [X] T011 Audit row for `core.util_replace_file` and runs of `core.util_replace_file`, `core.workspace_archive_standalone`, `cli.archive_deep_path` (run 2026-12-21: pass)

## Phase 7: Review follow-ups (FR-008..FR-010)

- [X] T012 A manifest that was not saved: message and removal of the old manifest in src/cli/studio/studio_album_export.cpp, code `ws.archive.folder_flush` in src/workspace/archive.cpp; test switches `Host::exportFaults` (studio_core.h), `ArchiveRequest::replaceOptions` (archive.h) and `SaveStep::FolderFlush` (platform.h); test `core.archive_manifest_not_saved` (written, not run)
- [X] T013 Include the system's reason in the failed-replace message (src/workspace/archive.cpp)
- [X] T014 Failed replace through exportArchive: tests/core/r6_archive/archive_replace_check.cpp, test `core.archive_replace_existing` (a forced replace fault, a folder flush fault, and on Windows an archive held open) (written, not run)
- [X] T015 Name the too-long path in the help text of exit 7 (exitTable) and in docs/cli/README.md; use `ws::kArchivePathTooLong` in exitCodeFor
- [X] T016 Regenerate docs/lab/reference/cli/command-catalog.md and the evidence-release cli.md (now tests/resources/generated/reference/cli/command-catalog.md; it already names the too-long path in exit 7; evidence-release/cli.md is a held record and is not rewritten)
- [X] T017 Audit rows and runs of `core.archive_manifest_not_saved` and `core.archive_replace_existing` (run 2026-12-21: pass)

## Phase 8: Review follow-ups 2 (FR-011..FR-014)

- [X] T018 `io.folder_flush` from saveAtomic (src/platform/platform.cpp, platform.h) and writeTextAtomic (src/core/project.cpp), `studio.io.folder_flush` from `Invocation::writeOutput` (src/cli/studio/studio_core.cpp); a case in tests/core/util/file_io_check.cpp
- [X] T019 One manifest rule for every export format and the album export: old bytes compared before the removal, file names only, no "original preserved" (src/cli/studio/studio_album_export.cpp)
- [X] T020 Planted cases in tests/core/r6_archive/archive_replace_check.cpp: new manifest in place and folder flush failed, old manifest held open, exported file in place and folder flush failed; the album export in tests/cli/studio/album_export/studio_album_export_check.cpp (written, not run)
- [X] T021 Audit rows AUDIT-02538 `core.archive_replace_existing` and AUDIT-02539 `core.archive_manifest_not_saved` in tests/test-audit.tsv (fingerprint `unknown` until the next census write)
- [X] T022 Runs of `core.util_save_atomic_faults`, `core.r6_studio_album`, `core.archive_replace_existing` and `core.archive_manifest_not_saved` (run 2026-12-21: pass)
- [X] T023 `platform::placeNewFile` (hard link, else a rename that never replaces) in include/midigenesis/core/platform.h and src/platform/, used by src/workspace/archive.cpp; cases in `core.archive_replace_existing` with a file planted just before the last step (FR-015) (written, not run; the Linux and macOS code was not compiled here)

## Phase 9: Review follow-ups 3 (FR-016..FR-019)

- [X] T024 `placeNewFile` flushes the file and the naming; one folder flush for every POSIX save, with the errors that mean "not supported" named one by one (src/platform/, include/midigenesis/core/platform.h) (the Linux and macOS code was not compiled here)
- [X] T025 A failed folder flush is a warning: `Invocation::writeOutput` (src/cli/studio/studio_core.cpp), `ArchiveReport::folderNotFlushed` (src/workspace/archive.cpp), src/cli/studio/studio_album_export.cpp, src/gui/mainwindow.cpp
- [X] T026 `midi::writeFileAtomic` passes `io.folder_flush` on (src/midi/smf.cpp)
- [X] T027 Check a disk for a safe naming step before the archive is built; `ws.archive.no_safe_name`; the command names `--overwrite`
- [X] T028 Tests: new `core.util_place_new_file`; cases in `core.archive_replace_existing`, `core.archive_manifest_not_saved` and `core.r6_studio_album`; audit row AUDIT-02540 (written, not run)
- [X] T029 Runs of the tests of T028 and `core.util_save_atomic_faults` (run 2026-12-21: pass)

## Dependencies

T002 -> T003/T006 -> T004/T005 -> T001 run -> T007. MVP: Phases 1-3.
