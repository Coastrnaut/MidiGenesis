# Tasks: The 32-lane round trip (MG-3584)

**Input**: spec.md, plan.md, data-model.md, contracts/round-trip.md
**Tests**: this feature is a test; written and compiled, not run (BUILD-1000).

## Phase 1: Setup

- [x] T001 Add section MG-3584 to the header comment of tests/core_standalone/lanes_check.cpp

## Phase 2: Foundational

- [x] T002 Add helpers `roundTripSong()` (the song of the Clarifications: lane 1 "Kit" drums, lanes 2..32 melodic with instrument = lane number, lane 2 "Bass", lanes 3/4 "Guitar", lanes 31/32 "Horn", lanes 6 and 20 empty, lane 10 a bend) and `snapshotOf(song)` (id, name, empty, locked per track) in tests/core_standalone/lanes_check.cpp

## Phase 3: User Story 1 - one song, every step (P1)

- [x] T003 [US1] Steps 1-4 in `mg3584RoundTrip`: declare, edit lane 31 by `id:<n>`, lock lane 32 by `id:<n>` and lane 2 by "Bass", JSON save and reopen; compare snapshots ("exactly lanes 2 and 32 locked", "lanes 6 and 20 empty") in tests/core_standalone/lanes_check.cpp
- [x] T004 [US1] Step 5: on the reopened song, lane 31 edit accepted and lane 32 edit refused naming "'Horn' (id <n>)" by checkLocksBeforeSaving
- [x] T005 [US1] Step 6: 2 ports refused (export.channels.needs_ports), 3 ports give per-port songs of 16, 15 and 1 lanes; the snapshot of their concatenation equals the reopened song's
- [x] T006 [US1] Steps 7-8: write and read each port file, import with keepEmptyLanes; 32 lanes in order with the same names, lanes 6 and 20 empty, lane 10's bend present; `midi::ReadLimits{}.maxTracks == 256`
- [x] T007 [US1] Call `mg3584RoundTrip` from MG_TEST_MAIN(lanes_check) (written, not run; run deferred to the final test run)

## Phase 4: Polish

- [x] T008 Compile lanes_check (--target, build token)
- [x] T009 Run core.lanes (run deferred to the final test run) _[ran: core.lanes Passed in gate 4 (MG-1000 run 20261215T024320Z, f9c3f0e7d) and gate 6 (MG-1000 run 20261215T072418Z, 9deed70b4) test-product.log; ticked by the ledger helper after checking both logs]_

## Dependencies

T002 before T003-T006; T003-T006 in order (one function).

## Parallel

None (one file).

## Strategy

Single story; the section is the deliverable.
