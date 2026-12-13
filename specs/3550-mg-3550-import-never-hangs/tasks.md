# Tasks: importing a MIDI file never hangs

**Input**: design documents in `specs/3550-mg-3550-import-never-hangs/`

**Tests**: written and compiled, not run; every run is deferred to the final test run.

## Phase 1: Foundation

- [ ] T001 Add setTempos, setMeters, kLastBar and the starts of the metre changes to include/midigenesis/core/time.h and src/core/time.cpp (FR-003, FR-004)

## Phase 2: User Story 1 (P1)

- [ ] T002 [US1] Use them and remove the searches per event in smfToComposition in src/midi/smf.cpp (FR-001, FR-002)
- [ ] T003 [US1] Write the case limit in tests/core_standalone/import_scale_check.cpp and register backlog.mg_3550.ac01_near_event_limit in tests/workspace_import.cmake (FR-001, SC-001)

## Phase 3: User Story 2 (P1)

- [ ] T004 [US2] Write the case same with the old search as the reference and register backlog.mg_3550.ac02_same_as_one_by_one (FR-002, FR-003, FR-004, SC-002)

## Phase 4: Checks

- [ ] T005 Remove the two rows of src/core/time.cpp from tests/core_standalone/order_sites.tsv
- [ ] T006 Compile the touched libraries and tests, warnings as errors
- [ ] T007 Run the tests (run deferred to the final test run)

## Dependencies

T001 before all others.
