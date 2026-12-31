# Tasks: What is saved of a very big song can be read again

**Input**: specs/4922-mg-4922-big-song-can-be-read-back/ (spec, plan, research, data-model, contracts/limits.md, quickstart)

**Tests**: asked for by the spec (SC-004). Each story's test task comes before its code tasks. A box is ticked only from a log.

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: backlog.mg_4922.big_song no. 424, core.project_limits no. 31, core.project_large_import no. 5982, test_autosave_failure_notice no. 1777 and core.workspace_health_standalone no. 5700 Passed. "g34d" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 2 (kept as reads-g34d-block2.md, sha256 577f85c8a9), read at cd0451833d. Ticked by hand on 2026-12-30.

## Phase 1: Setup

- [x] T001 (gate 32; g34d) Register `core.project_limits` and `backlog.mg_4922.big_song` in `tests/core/CMakeLists.txt`

## Phase 2: Foundational

- [x] T002 (gate 32; g34d) Add `Json::ownTextLimits(bytes)` ("at most `bytes`, and `bytes / 2 + 1` values") in `include/midigenesis/core/json.h`

## Phase 3: User Story 1 - A song that was saved opens again (P2)

**Goal**: every version that a song folder accepts can be read. **Independent test**: `backlog.mg_4922.big_song`

- [x] T003 (gate 32; g34d) [P] [US1] Test the densest texts against `ownTextLimits` in `tests/core_standalone/project_limits_check.cpp`
- [x] T004 (gate 32; g34d) [P] [US1] Test 2,000,000 controller points: save, open again, export, check, import, compare, in `tests/core/r6_archive/archive_check_check.cpp` (mode `big_song`)
- [x] T005 (gate 32; g34d) [US1] Read score, plan and wishes with `ownTextLimits(kMaxBlobBytes)` in `src/workspace/envelope.cpp`
- [x] T006 (gate 32; g34d) [P] [US1] The same in `src/workspace/archive_check.cpp` and `src/workspace/archive_renders.cpp`
- [x] T007 (gate 32; g34d) [P] [US1] The same for private marks in `src/workspace/private_present.cpp`

## Phase 4: User Story 2 - A recovery copy can be used (P1)

**Goal**: what is written as a copy can be read, or is refused. **Independent test**: `core.project_limits`

- [x] T008 (gate 32; g34d) [US2] Test project file, journal state, recovery copy and kept edit at a lowered limit, earlier files unchanged; 2,600,000 controller points at the real limit; in `tests/core_standalone/project_limits_check.cpp`. The notice, once, in `tests/gui/test_autosave_failure_notice.cpp`
- [x] T009 (gate 32; g34d) [US2] `kMaxProjectJsonElements` "38,347,923", header read with `projectJsonLimits`, `checkProjectText` (`project.too_large`, 256 MiB), `setProjectFileLimitForTest`, both `saveProject` in `include/midigenesis/core/project.h` and `src/core/project.cpp`
- [x] T010 (gate 32; g34d) [US2] Journal: refuse a state above the limit (`journal.too_large`) in `src/core/project.cpp`; tell it once and keep the label in `src/gui/mainwindow.cpp`
- [x] T011 (gate 32; g34d) [P] [US2] Kept edits: size check and `ownTextLimits` in `src/workspace/kept_edits.cpp`; pass the message of a refused recovery copy on in `src/workspace/disk_fault.cpp`
- [x] T012 (gate 32; g34d) [P] [US2] Call `checkProjectText` in `src/cli/studio/studio_commands.cpp`, `src/cli/studio/studio_album_export.cpp`, `src/cli/studio/studio_lab.cpp` and `src/cli_ws/ws_cli.cpp` (exit code 6, on `studio` as `studio.export.too_large`)
- [x] T013 (gate 32; g34d) [P] [US2] Read a library score with `projectJsonLimits` in `src/gui/mainwindow.cpp`

## Phase 5: User Story 3 - The limit is said in words (P2)

**Goal**: size, limit and result in one sentence. **Independent test**: `core.project_limits`

- [x] T014 (gate 32; g34d) [US3] Test the message and the unchanged store in `tests/core_standalone/project_limits_check.cpp`
- [x] T015 (gate 32; g34d) [US3] `tooLargeToStore` in `include/midigenesis/workspace/blob_store.h` and `src/workspace/blob_store.cpp`; use it in `src/workspace/store.cpp` and `src/workspace_qt/sqlite_store.cpp`

## Phase 6: Polish

- [x] T016 (gate 32 for the test's number; text: docs/cli/README.md:2977 and migrations.md:37; g34d; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt) [P] Say the limits in `docs/cli/README.md` and `docs/lab/engineering/rounds/migrations.md`; state the new number in `tests/core_standalone/project_large_import_check.cpp`
- [x] T019 (gate 32; g34d) [US1] Test a kept candidate of a song with 1,010,000 controller points after opening again, in `tests/core_standalone/project_limits_check.cpp`, and read candidate records and note changes with the limit of the store in `src/orchestration/candidates/`, `src/orchestration/agent_findings.cpp`, `proposal_detail.cpp`, `refused_answer.cpp`, `src/workspace/service.cpp`, `history_manifest.cpp`, `storage_budget.cpp` and `src/cli_ws/ws_cli.cpp`
- [ ] T017 Run the plants: `P4922-1` (general limit for a version) turns `big_song` red; `P4922-2` (no size check), (`P4922-3` is with MG-4877 now) `P4922-4` (old message) and `P4922-5` (the old numbers of values) turn `core.project_limits` red; `P4922-6` (refused without the notice) turns the autosave notice test red; `P4922-7` (a candidate read with the general limit) turns `core.project_limits` red
- [x] T020 (gate 32; g34d) [US2] The size check in the newer ways that write a project file: `src/cli/main.cpp`, `src/cli/mgl_cli.cpp` and `src/core/plan_project_pair.cpp`; test in `tests/core_standalone/project_limits_check.cpp` (a plan saved with its project)
- [x] T018 (gate 32; g34d) Run the earlier tests of archive, project, journal, kept edits, envelope and stores (SC-004)

## Dependencies

T001 and T002 come first. US1, US2 and US3 do not wait for each other. T010 comes after T009 (same file). T008, T014 and T003 change the same file, one after the other. Phase 6 is last.

## Parallel Example

US1: T006 and T007 together. US2: T011, T012 and T013 together after T009.

## Implementation Strategy

US2 has the most value. It needs MG-4877 and MG-4496, on which the branch is built. US1 and US3 follow in the same part.
