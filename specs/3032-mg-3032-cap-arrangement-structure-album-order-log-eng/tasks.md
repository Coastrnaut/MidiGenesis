# Tasks: The album run's decision log names its run and songs (MG-3032)

**Input**: specs/3032-mg-3032-cap-arrangement-structure-album-order-log-eng/ (spec.md, plan.md, research.md, data-model.md, contracts/)

**Tests**: the feature is a contract test (core.album_order_log).

## Phase 1: Setup

- [ ] T001 Create tests/r6/autonomy/album/album_order_log_check.cpp with `MG_TEST_MAIN_ARGS(album_order_log_check, ...)` taking ROOT, including album_loop_common.h, printing "album_order_log_check: OK"

## Phase 2: Foundational

- [ ] T002 In the same file, a `namingDiff(records, runNo, trackIds)` function returning "" or the first mismatch over album_budget `split[].track`, first-pass album_track `track`/`branch` (`auto-album/run-N/<id>`), album_stop `run`/`branch` (`auto-album/run-N`)/`track_branches`, and every record's `run` equal to the first record's run (data-model.md)

## Phase 3: User Story 1 - The log names run and songs (P1)

- [ ] T003 [US1] Load clean-4 with `loadAlbum(root, "clean-4", false)`, run it on an AlbumWorld, read `records(run)`; `namingDiff` is "" (FR-001..FR-004)
- [ ] T004 [US1] `verifyDecisionChain` intact with checked == records.size() (FR-005)
- [ ] T005 [US1] A second run on the same world: run 2, `namingDiff` "" for run 2 and its chain intact (edge case, Clarifications Q5)

## Phase 4: User Story 2 - Planted logs are rejected (P1)

- [ ] T006 [US2] Copies of the run-1 records: stop `evaluation.run` + 1; one album_track `evaluation.track` changed; one record other than the last removed; two album_track records swapped. Each breaks `verifyDecisionChain` at the changed position; the two edits also give a non-empty `namingDiff` (FR-006)

## Phase 5: Polish

- [ ] T007 Register in tests/core/CMakeLists.txt beside core.r6_auto_album_locality: `mg_test_program(mg_core_tests album_order_log_check ...)`, link mg_core, `add_test(NAME core.album_order_log ...)` with PASS "album_order_log_check: OK", TIMEOUT 300; re-run configure; build mg_core_tests through the token and run the test

## Dependencies

T001 -> T002 -> T003 -> T004, T005, T006 -> T007. One file except T007; no [P] tasks.

## Implementation strategy

MVP = US1; US2 adds the planted copies.
