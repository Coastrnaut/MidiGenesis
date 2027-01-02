# Tasks: An evidence bundle is never called complete when a folder could not be read

**Input**: Design documents from `/specs/4089-mg-4089-bundle-listing-errors-refused/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md

**Tests**: asked for by FR-006 and by the lead (a plant for each main rule).

## Phase 1: Setup

- [ ] T001 Register `mg_evidence_listing_test` and the `evidence.listing_*` tests in `tests/evidence/CMakeLists.txt`

## Phase 2: Foundational

- [ ] T002 Add `ListedEntry`, `listAll`, `listFolder` and `setListFaultHook` in `tools/evidence/files.h` and `tools/evidence/files.cpp`: whole, or a refusal; never a part

## Phase 3: User Story 1 - An incomplete run is not bundled (P1)

**Goal**: no bundle from a part of a run; an earlier bundle stays.

**Independent Test**: `evidence.listing_bundle`, `evidence.listing_denied`

- [ ] T003 [US1] Test the refusal, the earlier bundle byte for byte, no new file, a link to nothing, and the same bundle afterwards, in `tests/evidence/listing/test_listing.cpp` (mode bundle)
- [ ] T004 [US1] Test the case of report R297 through the program with a folder that may not be listed, in `tests/evidence/listing/denied.cmake`; it fails if the account can list the folder
- [ ] T005 [US1] Use `listAll` before anything is read or written, and name an earlier bundle, in `tools/evidence/bundle.cpp`

## Phase 4: User Story 2 - A partial lineage check gives no result (P2)

**Goal**: no outcome from a part of the records.

**Independent Test**: `evidence.listing_lineage`

- [ ] T006 [US2] Test three good records whose listing fails at the second, in `tests/evidence/listing/test_listing.cpp` (mode lineage)
- [ ] T007 [US2] Use `listFolder` in `lineageCheck`, `tools/evidence/lineage.cpp`

## Phase 5: Polish

- [ ] T008 Test a run without an executable, a record that is no JSON, changed seeds and command lines, a repeated table id (mode lineage) and 65,536 files (mode zip64) with fixed results, in `tests/evidence/listing/test_listing.cpp`
- [ ] T009 Build, and run the new tests and the tests from before named in `specs/4089-mg-4089-bundle-listing-errors-refused/quickstart.md`
- [ ] T010 Run the plants: `P4089-1` (no check after the walk) turns `listing_bundle`, `listing_denied` and `listing_lineage` red; `P4089-2` (the old bundle deleted) turns `listing_bundle` and `listing_denied` red; `P4089-3` (a part of the records is checked) turns `listing_lineage` red

## Dependencies & Execution Order

T001 and T002 first. US1 and US2 don't depend on each other. T008 to T010 last.

## Parallel Example

T003 and T004 are in different files and can be written at the same time.

## Implementation Strategy

US1 is the smallest useful part: it protects the bundle. US2 follows on the same listing.
