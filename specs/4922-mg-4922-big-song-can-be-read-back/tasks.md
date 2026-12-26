# Tasks: What is saved of a very big song can be read again

**Input**: specs/4922-mg-4922-big-song-can-be-read-back/ (spec, plan, research, data-model, contracts/limits.md, quickstart)

**Tests**: asked for by the spec (SC-004). Each story's test task comes before its code tasks. A box is ticked only from a log.

## Phase 1: Setup

- [ ] T001 Register `core.project_limits` and `backlog.mg_4922.big_song` in `tests/core/CMakeLists.txt`

## Phase 2: Foundational

- [ ] T002 Add `Json::ownTextLimits(bytes)` ("at most `bytes`, and `bytes / 2 + 1` values") in `include/midigenesis/core/json.h`

## Phase 3: User Story 1 - A song that was saved opens again (P2)

**Goal**: every version that a song folder accepts can be read. **Independent test**: `backlog.mg_4922.big_song`

- [ ] T003 [P] [US1] Test the densest texts against `ownTextLimits` in `tests/core_standalone/project_limits_check.cpp`
- [ ] T004 [P] [US1] Test 2,000,000 controller points: save, open again, export, check, import, compare, in `tests/core/r6_archive/archive_check_check.cpp` (mode `big_song`)
- [ ] T005 [US1] Read score, plan and wishes with `ownTextLimits(kMaxBlobBytes)` in `src/workspace/envelope.cpp`
- [ ] T006 [P] [US1] The same in `src/workspace/archive_check.cpp` and `src/workspace/archive_renders.cpp`
- [ ] T007 [P] [US1] The same for private marks in `src/workspace/private_present.cpp`

## Phase 4: User Story 2 - A recovery copy can be used (P1)

**Goal**: what is written as a copy can be read, or is refused. **Independent test**: `core.project_limits`

- [ ] T008 [US2] Test project file, journal (one state, whole file, damaged last state), recovery copy and kept edit at a lowered limit, earlier files unchanged, and a project file of 2,600,000 controller points at the real limit, in `tests/core_standalone/project_limits_check.cpp`
- [ ] T009 [US2] `kMaxProjectJsonElements` "38,347,923", header read with `projectJsonLimits`, `checkProjectText` (`project.too_large`, 256 MiB), `setProjectFileLimitForTest`, both `saveProject` in `include/midigenesis/core/project.h` and `src/core/project.cpp`
- [ ] T010 [US2] Journal: refuse a state above the limit (`journal.too_large`), read the last 256 MiB, in `src/core/project.cpp`
- [ ] T011 [P] [US2] Kept edits: size check and `ownTextLimits` in `src/workspace/kept_edits.cpp`; pass the message of a refused recovery copy on in `src/workspace/disk_fault.cpp`
- [ ] T012 [P] [US2] Call `checkProjectText` in `src/cli/studio/studio_commands.cpp`, `src/cli/studio/studio_album_export.cpp`, `src/cli/studio/studio_lab.cpp` and `src/cli_ws/ws_cli.cpp` (exit code 6, on `studio` as `studio.export.too_large`)
- [ ] T013 [P] [US2] Read a library score with `projectJsonLimits` in `src/gui/mainwindow.cpp`

## Phase 5: User Story 3 - The limit is said in words (P2)

**Goal**: size, limit and result in one sentence. **Independent test**: `core.project_limits`

- [ ] T014 [US3] Test the message and the unchanged store in `tests/core_standalone/project_limits_check.cpp`
- [ ] T015 [US3] `tooLargeToStore` in `include/midigenesis/workspace/blob_store.h` and `src/workspace/blob_store.cpp`; use it in `src/workspace/store.cpp` and `src/workspace_qt/sqlite_store.cpp`

## Phase 6: Polish

- [ ] T016 [P] Say the limits in `docs/cli/README.md` and `docs/lab/engineering/rounds/migrations.md`; state the new number in `tests/core_standalone/project_large_import_check.cpp`
- [ ] T017 Run the plants: `P4922-1` (general limit for a version) turns `big_song` red, `P4922-2` (no size check), `P4922-3` (a journal above the limit gives nothing), `P4922-4` (old message) and `P4922-5` (the old numbers of values for project file and journal) turn `core.project_limits` red
- [ ] T018 Run the earlier tests of archive, project, journal, kept edits, envelope and stores (SC-004)

## Dependencies

T001 and T002 come first. US1, US2 and US3 do not wait for each other. T010 comes after T009 (same file). T008, T014 and T003 change the same file, one after the other. Phase 6 is last.

## Parallel Example

US1: T006 and T007 together. US2: T011, T012 and T013 together after T009.

## Implementation Strategy

US2 has the most value (the journal). US1 and US3 follow in the same part.
