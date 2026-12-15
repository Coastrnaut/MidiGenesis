# Tasks: Empty lanes and 32-lane layouts (MG-3581)

**Input**: spec.md, plan.md, data-model.md, contracts/lanes-layout-import.md
**Tests**: written and compiled, not run (BUILD-1000). A task that would run a test says "run deferred to the final test run".

## Phase 1: Setup

- [x] T001 Confirm `lanes_check` (core.lanes, MG-3580 T001) is the test program; add section MG-3581 to its header comment in tests/core_standalone/lanes_check.cpp

## Phase 2: Foundational

- [x] T002 Declare `kMaxLanes = 32`, `struct LaneSpec {name, role, program}` and `declareLanes(Composition&, const std::vector<LaneSpec>&) -> Result<std::vector<StableId>>` in include/midigenesis/core/lanes.h
- [x] T003 Declare `struct ImportOptions { bool keepEmptyLanes = false; }` and the overload `smfToComposition(const SmfFile&, ImportReport&, const ImportOptions&)` in include/midigenesis/midi/smf.h

## Phase 3: User Story 1 - a 27-lane chart keeps all its lanes (P1)

- [x] T004 [US1] Implement the kept empty lane in pass 2 of src/midi/smf.cpp: format 1, file track >= 1, named, no score track from it; channel/program from its program change, else the channel of a role mark, else 0; role from the role mark, else the name when it is a role name, else drums on channel 10, else other; engine "import"; new ID. The two-argument function calls the overload with defaults.
- [x] T005 [US1] In lanes_check.cpp section MG-3581: 27 lanes with lanes 5 and 27 empty; JSON save and reopen keep 27 lanes (IDs, names, order); export has 28 tracks with names; import with the option gives 27 names in order with lanes 5 and 27 empty; without it 25 lanes and the same song document as a plain import (written, not run)

## Phase 4: User Story 2 - declare a lane table (P1)

- [x] T006 [US2] Implement `declareLanes` in src/core/lanes.cpp: refuse more than 32 (`lane.too_many`: "a lane layout holds at most 32 lanes; this one has <n>") and a program outside 0..127 (`lane.invalid`: "lane <k> '<name>': instrument <p+1> is outside 1..128") before changing anything; append empty tracks with new IDs; channel 9 for drums/percussion, else 0..15 without 9 in turn after the song's existing melodic tracks
- [x] T007 [US2] In lanes_check.cpp: 32 lanes accepted (32 distinct non-zero IDs in order, names, roles, programs, empty); 33 refused, song unchanged; program 128 refused, song unchanged; duplicate names accepted; 0 lanes accepted (written, not run)

## Phase 5: User Story 3 - nothing else caps the lanes (P2)

- [x] T008 [US3] In lanes_check.cpp: a 32-lane song with notes validates without errors; 32 locked lanes all changed are refused and the text ends with "and 24 more." (written, not run)

## Phase 6: Polish

- [x] T009 Compile mg_core and lanes_check (--target, build token) together with MG-3580, MG-3582..3584
- [x] T010 Run core.lanes (run deferred to the final test run) _[ran: core.lanes Passed in gate 4 (MG-1000 run 20261215T024320Z, f9c3f0e7d) and gate 6 (MG-1000 run 20261215T072418Z, 9deed70b4) test-product.log; ticked by the ledger helper after checking both logs]_

## Dependencies

T002-T003 first; US1 and US2 independent; US3 uses US2's declareLanes. T009 after all code.

## Parallel

T004 (smf.cpp) and T006 (lanes.cpp) touch different files.

## Strategy

MVP: US1 (lanes lost on import). US2 is the entry point the chart reader can reuse.
