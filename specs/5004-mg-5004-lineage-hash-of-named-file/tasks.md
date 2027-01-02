# Tasks: A lineage record holds the hash of the file it names

**Input**: Design documents from `/specs/5004-mg-5004-lineage-hash-of-named-file/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md

**Tests**: asked for by the lead.

## Phase 1: Setup

- [x] T001 Copy the made-up fixture run into the test's own folder and add `E-81/notes.txt` and `E-81/logs/a.txt`, in `tests/evidence/listing/test_listing.cpp` (mode lineage)

## Phase 2: User Story 1 - The record is true for every file (P1)

**Goal**: one entry with its own hash for each named file.

**Independent Test**: `evidence.listing_lineage`

- [x] T002 [US1] Test the lists [notes], [result, notes], [notes, result] and one with a file in a deeper folder: entries, hashes, the run once, then `lineage_ok`; and a changed notes file is named, in `tests/evidence/listing/test_listing.cpp`
- [x] T003 [US1] Hash `content/<path>`, name the entry `r6:result/<folder>` for result.json and `r6:result/<path>` for any other file, and record a run once, in `tools/evidence/lineage.cpp`

## Phase 3: Polish

- [x] T004 Build, and run the new test and the tests from before named in `specs/5004-mg-5004-lineage-hash-of-named-file/quickstart.md`; the reference record `tests/r6/paper/lineage/golden-lineage.json` stays unchanged
- [x] T005 (decision 494: planted runs not made) Run the plants: `P5004-1` (always result.json) and `P5004-2` (one name for each run) turn `evidence.listing_lineage` red

## Dependencies & Execution Order

T001, T002, T003, then T004 and T005.

## Parallel Example

None; it is one test file and one source file.

## Implementation Strategy

One story, delivered at once.
