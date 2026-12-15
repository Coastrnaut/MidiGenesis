# Tasks: turning a MIDI file into a song never hangs

**Input**: design documents in `specs/3550-mg-3550-import-never-hangs/`

**Tests**: written and compiled, not run; every run is deferred to the final test run.

## Phase 1: Foundation

- [X] T001 Add setTempos, setMeters, kLastBar and the starts of the metre changes to include/midigenesis/core/time.h and src/core/time.cpp (FR-003, FR-004)

## Phase 2: User Story 1 (P1)

- [X] T002 [US1] Use them and remove the searches per event in smfToComposition in src/midi/smf.cpp (FR-001, FR-002)
- [X] T003 [US1] Write the case limit in tests/core_standalone/import_scale_check.cpp and register backlog.mg_3550.ac01_near_event_limit in tests/workspace_import.cmake (FR-001, SC-001)

## Phase 3: User Story 2 (P1)

- [X] T004 [US2] Write the case same with the old search as the reference and register backlog.mg_3550.ac02_same_as_one_by_one (FR-002, FR-003, FR-004, SC-002)

## Phase 4: Checks

- [X] T005 Remove the two rows of src/core/time.cpp from tests/core_standalone/order_sites.tsv
- [X] T006 Compile the touched libraries and tests, warnings as errors
- [x] T007 Run the tests (run deferred to the final test run) _[ran: backlog.mg_3550.ac01_near_event_limit, backlog.mg_3550.ac02_same_as_one_by_one Passed in gate 4 (MG-1000 run 20261215T024320Z, f9c3f0e7d) and gate 6 (MG-1000 run 20261215T072418Z, 9deed70b4) test-product.log; ticked by the ledger helper after checking both logs]_

## Dependencies

T001 before all others.

## Phase 5: Convergence

- [X] T008 Add one million notes that are open at once and key texts that agree with their signature to the case limit in tests/core_standalone/import_scale_check.cpp per SC-001 (partial)

## Phase 6: Convergence

- [X] T009 Let setTempos and setMeters in src/core/time.cpp take the list of the time map itself, and check it in the case same of tests/core_standalone/import_scale_check.cpp per FR-004 (partial; reader, 2026-12-13)
- [X] T010 Say in spec.md that only the conversion is covered, not playing or analysing such a song (reader, 2026-12-13)
