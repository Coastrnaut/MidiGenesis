# Tasks: No hash or record of the evidence tool is made from a partial list of files

**Input**: Design documents from `/specs/5003-mg-5003-evidence-walks-refuse-partial-lists/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md; the listing of MG-4089

**Tests**: asked for by SC-002 and SC-003.

## Phase 1: Setup

- [ ] T001 Declare `releaseOutputs` in `tools/evidence/release.h` and `filesOutside` in `tools/evidence/kit/run/run.h`, so that a test can call them

## Phase 2: Foundational

- [ ] T002 Add `bytesOrRefuse` and `sha256OrRefuse` (exit 3, `evidence.io.read`, naming the file) in `tools/evidence/files.h` and `tools/evidence/files.cpp`

## Phase 3: User Story 1 - A folder hash stands for the whole folder (P1)

**Goal**: no hash or list from a part of a folder.

**Independent Test**: `evidence.listing_walks`

- [ ] T003 [US1] Test each hash and list with a fixed value without a fault and a refusal that names `sub/deep` with one, and an unreadable file, in `tests/evidence/listing/test_listing.cpp` (mode walks)
- [ ] T004 [P] [US1] `sha256Path` in `tools/evidence/run_state.cpp`
- [ ] T005 [P] [US1] `listingSha256` in `tools/evidence/kit/records/record.cpp`
- [ ] T006 [P] [US1] `workspaceListingSha256` in `tools/evidence/kit/run/run.cpp`
- [ ] T007 [P] [US1] `filesUnder` and `outputsOf` in `tools/evidence/journal.cpp`
- [ ] T008 [P] [US1] `scriptsSha256` in `tools/evidence/experiments.cpp`
- [ ] T009 [P] [US1] `releaseOutputs` in `tools/evidence/release.cpp`
- [ ] T018 [P] [US1] `kit sanitize` in `tools/evidence/kit/records/sanitize.cpp` and `kit recipe-callers` in `tools/evidence/kit/recipes/recipe_decide.cpp`, with a fault in the first and in the second list tested in `tests/evidence/listing/test_listing.cpp` (mode walks)

## Phase 4: User Story 2 - A check does not pass on a partial list (P2)

**Goal**: no clean result from a part of the files.

**Independent Test**: `evidence.listing_walks` (stray files), `evidence.listing_denied` (operator scan)

- [ ] T010 [US2] Test the operator scan with a folder that may not be listed, in `tests/evidence/listing/denied.cmake`
- [ ] T011 [US2] `filesOutside` in `tools/evidence/kit/run/run.cpp`
- [ ] T012 [P] [US2] The leak scan in `tools/evidence/kit/packet/packet.cpp`
- [ ] T013 [P] [US2] `outputCount` in `tools/evidence/entries/e15.cpp`
- [ ] T014 [P] [US2] The scan in `tools/evidence/ne6_operator_scan.cpp` (exit 7, `evidence.input.unreadable`)
- [ ] T015 [P] [US2] `filesUnder` in `tools/evidence/op_child.cpp` (exit 3, `op.io.list`)

## Phase 5: Polish

- [ ] T016 Build, and run the new tests and the tests from before named in `specs/5003-mg-5003-evidence-walks-refuse-partial-lists/quickstart.md`
- [ ] T017 Run the plants: `P4089-1` (no check after the walk) and `P5003-1` (an unreadable file has an empty hash) and `P5003-2` (the view lists a part) turn `evidence.listing_walks` red

## Dependencies & Execution Order

T001 and T002 first, then T003 to T015 in any order, then T016 and T017.

## Parallel Example

T004 to T009 and T018 are in different files.

## Implementation Strategy

US1 is the smallest useful part. US2 follows on the same listing.
