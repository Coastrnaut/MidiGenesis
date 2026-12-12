# Tasks: Deep-path archive export works or refuses up front (MG-1282)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/archive-path-limit.md, quickstart.md

## Phase 1: Setup

- [ ] T001 Write tests/cli/archive_deep_path.cmake (planted project; cases: short path exports; deep target + short TEMP exports with equal manifest entries under a fixed `--clock`; deep target + deep TEMP refuses with `ws.archive.path_too_long`, refusal exit, 0 new entries in target and TEMP; a sweep of working-folder depths across the limit (TEMP equally deep) where every run either exports or refuses with the code, never another failure, including one depth each side of the boundary; non-Windows: all export) printing `archive_deep_path: OK`; register `cli.archive_deep_path` in tests/cli/CMakeLists.txt (Qt builds)

## Phase 2: Foundational

- [ ] T002 In src/workspace/archive.cpp fix `stagingDepth` to count the real backup folder name length (backupFolderName, 28 characters) and the -journal/-wal/-shm suffixes; declare the limit/bound helper in include/midigenesis/workspace/archive.h for the studio caller

## Phase 3: User Story 1 - A deep export is refused before anything is written (P1)

**Independent test**: deep case of `cli.archive_deep_path` refuses with the code and leaves nothing.

- [ ] T003 [US1] In exportArchive (src/workspace/archive.cpp) compute the deepest path (target, partial file, staging parent + staging name + depth) before creating anything; when neither staging parent fits, or target/partial reach 259 (Windows only), return `ws.archive.path_too_long` with message "the archive export would write a path of N characters, at or over the Windows limit of 259, below <export folder or temporary folder (TEMP)>; move the project or export to a shorter folder"
- [ ] T004 [US1] In src/cli/studio/studio_album_export.cpp include the manifest file beside the archive in the same bound before calling the export
- [ ] T005 [US1] Map `ws.archive.path_too_long` to the refusal exit in exitCodeFor (src/cli/studio/studio_core.cpp)

## Phase 4: User Story 2 - Export still works wherever it can (P1)

**Independent test**: short and deep-target/short-TEMP cases export with equal manifest entries.

- [ ] T006 [US2] stagingParent uses the same bound so the check and the chosen layout agree (src/workspace/archive.cpp); run existing archive tests (test_workspace_archive, workspace_archive_check, MG-1139 tests)

## Phase 5: Polish

- [ ] T007 Audit row for `cli.archive_deep_path` in tests/test-audit.tsv; run `archive` and `^(governance|docs)\.` tests

## Dependencies

T002 -> T003/T006 -> T004/T005 -> T001 run -> T007. MVP: Phases 1-3.
