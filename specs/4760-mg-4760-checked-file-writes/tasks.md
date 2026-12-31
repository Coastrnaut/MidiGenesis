# Tasks: A file is reported as written only when it is

**Input**: Design documents from `specs/4760-mg-4760-checked-file-writes/`

**Tests**: required, with a plant (plan.md, Plants).

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: core.checked_writes no. 712, cli.audibility no. 4409, core.factory_picks no. 715, cli.factory_pick no. 3974 and cli.r6_studio_metric_card no. 4225 Passed. "g34d" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 2 (kept as reads-g34d-block2.md, sha256 577f85c8a9), read at cd0451833d. Ticked by hand on 2026-12-30.

## Phase 1: Setup

- [x] T001 (gate 32; g34d) Register `core.checked_writes` (program `checked_writes_check`, which also compiles `src/cli/seam_preview_cli.cpp` and `src/cli/factory_post_cli.cpp`) in `tests/core/CMakeLists.txt`

## Phase 2: Foundational

- [x] T002 (gate 32; g34d) Add `setSaveFaultForTest` to `include/midigenesis/core/platform.h` and `src/platform/platform.cpp`; off by default, no product caller

## Phase 3: User Story 1 - A full disk is reported (P1)

**Goal**: an error that names the file, no cut-off file. **Independent test**: one failing file in each command.

- [x] T003 (gate 32; g34d) [US1] Test in `tests/core_standalone/checked_writes_check.cpp`: seam preview, metric cards with an older page, provenance, picks: exit code, code, file name in the error, no cut-off file, older page unchanged; the same run without the failure succeeds (FR-001, FR-002, FR-003, SC-001, SC-002)
- [x] T004 (gate 32; g34d) [US1] Test in `tests/core_standalone/checked_writes_check.cpp`: an existing provenance record is refused and unchanged (FR-004)
- [x] T005 (gate 32; g34d) [P] [US1] Use `saveAtomic` in `src/cli/seam_preview_cli.cpp`, name the file in the error
- [x] T006 (gate 32; g34d) [P] [US1] Use `saveAtomic` in `src/cli/studio/studio_metric_cards.cpp`
- [x] T007 (gate 32; g34d) [P] [US1] Use `saveNew` in `src/cli/factory_post_cli.cpp` (FR-004)
- [x] T008 (gate 32; g34d) [P] [US1] Use `saveAtomic` in `src/orchestration/factory_picks.cpp`, name the file in the error

## Phase 4: User Story 2 - A mix that was not copied is not planned (P1)

**Goal**: no job with a wrong mix. **Independent test**: the place of one file is blocked.

- [x] T009 (gate 32; g34d) [US2] Case in `tests/cli/audibility.cmake`: a blocked `gain.tsv` and a file that this mix does not have: exit 7, `studio.output.exists` (MG-4917), the file named, nothing written; a copy that fails: exit 3, `studio.io.audibility`, in `checked_writes_check.cpp` (FR-005)
- [x] T010 (gate 32; g34d) [US2] Check read, the mix's hash before the first copy, each copy and the job folder's hash in `src/cli/studio/studio_audibility.cpp` (FR-005)

## Phase 5: User Story 3 - The developer's test values are complete (P3)

**Goal**: no cut-off test value. **Independent test**: the same injected failure.

- [x] T011 (gate 32; g34d) [US3] Test in `tests/core_standalone/checked_writes_check.cpp`: `studio theory fixtures generate` with one failing file (FR-001, FR-003)
- [x] T012 (gate 32; g34d) [US3] Use `saveAtomic` for the files and the manifest in `src/cli/studio/studio_theory_fixtures.cpp`

## Phase 6: Polish

- [ ] T013 Plant P4 in `C:/GIT/MidiGenesis-tmp/w-4757/plants/`: today's writers turn every case red; log kept there
- [x] T014 (gate 32; g34d) Run the tests of `specs/4760-mg-4760-checked-file-writes/quickstart.md`, unchanged ones included (FR-006, FR-007, SC-003)

## Dependencies

MG-4757 T003 (`saveNew`) first. T001 and T002 before the stories; the stories are independent. T005 to T008 change different files and can run in parallel.

## Implementation Strategy

US1 and US2 protect a person's files; US3 is the same change for developers.
