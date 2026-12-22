# Tasks: An interrupted export never leaves half a file (MG-3922)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/test.md, quickstart.md in this folder
**Tests**: the feature has its named test (`backlog.cap_0502.ac04_atomic_export`)

## Phase 1: Setup

- [x] T001 Record the FR-005 sweep in the commit (plan §Grep result: one export write found, src/export/part_clip.cpp `writeAll`)
  Note: Done: the FR-005 sweep is recorded in plan.md (Grep result) and commit 90cc103980: one direct export write, src/export/part_clip.cpp writeAll.

## Phase 2: User Story 1 - An interrupted export never leaves half a file (P1)

**Goal**: at every fault point the old or the complete new file, and no leftovers.
**Independent Test**: `atomic_export_check`.

- [x] T002 [US1] Write tests/cli/studio/export/atomic_export_check.cpp (pattern of tests/cli/studio/export/export_take_check.cpp: in-memory store, `st::run`, a project from `<song.mgl>`): export version 1 as `mid` and as `musicxml` into folder `d` and keep the bytes; commit version 2 (one note fewer); export version 2 to an empty folder as the reference; then for each SaveStep Create, Write, Flush, Replace set `host.exportFaults.outputSave`, run `--overwrite` into `d`: code 3 `studio.io.output`, target bytes == version 1, folder names == the names before; FolderFlush: failure reported, target == reference, no extra names; no fault: target == reference; planted `partial-write` (a copy of the reference cut to half) refused by the comparison; log names `core.util_save_atomic_kill` and the MG-1041 bundle tests; print `atomic_export_check: OK`
  Note: Done: tests/cli/studio/export/atomic_export_check.cpp: mid and musicxml, Create/Write/Flush/Replace keep version 1 bytes and folder names (:187-199), FolderFlush reports and leaves the new file (:202-212), no-fault equals the reference, planted partial-write refused (:217-219), 10 failed exports and 0 leftovers (:230). Commit 633d6321a9 rewrote two comma-expression EXPECT lines as blocks.
- [x] T003 [US1] Register `backlog.cap_0502.ac04_atomic_export` in tests/core/CMakeLists.txt beside export_take_check (links mg_studio_cli and mg_core; arguments `${MG_FIXTURE_DIR}/r6/main/songs/main-01.mgl` and a scratch folder under the build tree; PASS "atomic_export_check: OK", TIMEOUT 600) and add a sorted row to tests/governance/gate_core_step/core-step-dropped-tests.tsv
  Note: Done: tests/core/CMakeLists.txt:1187-1189 and core-step-dropped-tests.tsv:302.
- [x] T004 [US1] In src/export/part_clip.cpp replace `writeAll` (std::ofstream) with `midi::writeFileAtomic`, keeping the same bytes and the same error result
  Note: Done: src/export/part_clip.cpp:21 midi::writeFileAtomic. File not created by this group (noted in the report).

- [x] T006 [US1] In src/cli/studio/studio_core.cpp `Invocation::writeOutput`, pass a test fault step to `platform::saveAtomic` (SaveOptions::failAt) instead of failing without writing; keep the no-fault path on `writeTextAtomic` and the `studio.io.output` code (plan §Found at implement)
  Note: Done: src/cli/studio/studio_core.cpp:393-400 test faults go through platform::saveAtomic with SaveOptions::failAt; the no-fault path stays on writeTextAtomic and studio.io.output. File not created by this group. The spec's AC2 wording was adjusted at implement (FolderFlush leaves the new file in place).

## Phase 3: Polish

- [x] T005 Build mg_core_tests; run the feature test and the touched-area tests (quickstart.md, including `backlog.mg3482`); record the outcomes in tasks.md notes
  Note: Done 2026-12-22: built mg_core_tests and the studio targets; backlog.cap_0502.ac04_atomic_export and the touched-area tests (save_atomic, studio, backlog.mg3482, export) pass in run t4.

## Dependencies

T001 -> T002 -> T003; T004 independent of T002/T003 ([P] in practice, different files); all -> T005.

## Implementation Strategy

Test and the part clip move together; one build.
