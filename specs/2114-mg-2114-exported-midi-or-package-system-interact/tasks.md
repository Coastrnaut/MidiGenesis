# Tasks: Concurrent exports never overwrite each other (MG-2114)

**Input**: specs/2114-mg-2114-exported-midi-or-package-system-interact/ (plan.md, spec.md, research.md, data-model.md, contracts/export-busy.md)

**Feature CTest regex**: `^backlog\.cap_0499a\.ac01_concurrent_exports_do_not_overwrite$`; touched areas:
`^backlog\.mg3524\.|^core\.r6_studio_(export_manifest|album)$|^cli\.studio\.album_|^backlog\.cap_017[0-9]\.|^cli\.catalog|^core\.r6_studio_catalog_schema$`
plus `ctest --preset agent-ninja-product` (tests/ and CMake files change).

**Planted fault** (in the test only): `wrong-guard-name` (the test holds a guard under the un-normalized folder name and runs
`--overwrite`; the export replaces the files, and the busy-and-unchanged verdict must reject that outcome). Test-only switch:
`Host::ExportFaults::occupyBeforePlace` (no product caller).

## Phase 1: Setup

- [ ] T001 Create tests/cli/studio/export/export_concurrency_check.cpp skeleton (Qt-free, Host and `runStudio` as tests/cli/studio/export/export_take_check.cpp) with one fixture project and one album

## Phase 2: Foundational

- [ ] T002 src/cli/studio/studio_album_export.cpp: `exportFolderLockName(dir)` = "mg-export-" + 32 hex of sha256(`fullPathName(dir)`, ASCII case folded when `caseRuleAt(dir)` ignores case), declared in src/cli/studio/studio_core.h; and `holdExportFolder(inv, dir)` returning nullptr under `--dry-run`, `studio.output.busy` when `acquire(false)` fails and not `createFailed()`, `studio.io.output` when `createFailed()`
- [ ] T003 src/cli/studio/studio_core.cpp exit mapping (near line 163): `studio.output.busy` -> 7

## Phase 3: User Story 1 - Two exports into one folder (P1)

**Independent test**: with the guard held, 3 of 3 commands exit 7 `studio.output.busy` and change 0 files; released, they succeed; another folder is unaffected.

- [ ] T004 [US1] Call `holdExportFolder` right after `outFolder` in `cmdExport` (line 257), `cmdAlbumExport` (1097) and `cmdAlbumExportLanes` (1190); keep the guard alive to the handler's return
- [ ] T005 [US1] src/cli/studio/studio_core.h `OutputSave`: add `bool placeNew = false;` and `ExportFaults::occupyBeforePlace` (test-only); src/cli/studio/studio_core.cpp `writeOutput` (line 381): with `placeNew` and no `--overwrite`, write `<target>.mgtmp-<pid>` then `platform::placeNewFile`; `io.exists` -> remove tmp, `studio.output.exists`; `io.no_exclusive_rename` -> remove tmp, `writeTextAtomic`, result `"placed": "replace"`; other errors -> `studio.io.output`; the temporary file name carries the pid, so a stale one from a crashed run is never placed
- [ ] T006 [US1] Set `placeNew = true` on every `OutputSave` the three commands pass (song file, export report, manifest, lane files) in src/cli/studio/studio_album_export.cpp
- [ ] T007 [US1] Fill export_concurrency_check.cpp: cases (a) held guard x 3 commands, with and without `--overwrite`, sha256 of every file unchanged; (b) released -> exit 0; (c) other folder -> exit 0; (d) `occupyBeforePlace` -> exit 7 `studio.output.exists`, stranger file unchanged; (e) relative and absolute names give one guard name; planted `wrong-guard-name` rejected by the verdict; print `export_concurrency_check: OK`
- [ ] T008 [US1] Register in tests/core/CMakeLists.txt next to export_take_check (line 1171): `mg_test_program(mg_core_tests export_concurrency_check cli/studio/export/export_concurrency_check.cpp)`, link `mg_studio_cli mg_core`, `mg_apply_flags`, `add_test(NAME backlog.cap_0499a.ac01_concurrent_exports_do_not_overwrite ...)` with PASS_REGULAR_EXPRESSION `export_concurrency_check: OK`, RUN_SERIAL, TIMEOUT 300

## Phase 4: Polish

- [ ] T009 [P] Add exit 7 `studio.output.busy` to the three commands' catalog rows (src/cli/studio/studio_album_export.cpp) and regenerate tests/resources/generated/reference/cli/command-catalog.md
- [ ] T010 Run the feature regex, the touched-area regex and `agent-ninja-product` through the test token; add the test to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops it

## Dependencies

T001, T002, T003 first; T004-T006 then T007; T008 after T007; T009-T010 last.

## Parallel examples

T002 with T001; T009 with T008.

## Implementation strategy

One increment, about 2.5 h; no split.
