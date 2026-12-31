---
description: "Task list for MG-5341: a repeated pinned run gets new ids however long the history is"
---

# Tasks: A repeated pinned run gets new ids however long the history is

**Input**: `specs/5341-mg-5341-pinned-run-ordinal-all-events/` (spec.md, plan.md, research.md, data-model.md, quickstart.md)

**Tests**: required and first. The commit with the tests stands before the commit with the repair.

**Boxes**: this branch does not build. A box is ticked only from a build or test log, with its path (tick rule of 2026-12-26).

## Phase 1: Foundation

- [x] T001 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.ws_event_ids_per_run no. 540, core.damage_context no. 698 Passed) Move the class that passes every question on from `tests/core_standalone/damage_context_check.cpp` to `tests/core_standalone/pass_through_reader.h`; `HidingReader` keeps only what it hides

## Phase 2: User Story 1 - the second run works on a very long history (P1)

**Goal**: FR-001. **Independent test**: `core.ws_event_ids_per_run`

- [x] T002 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.ws_event_ids_per_run no. 540 Passed) Test first, in `tests/core_standalone/ws_event_ids_per_run_check.cpp`: a stand-in for 1,000,002 events with the two oldest at the pinned time gives the count 2, and 1,000 ids made for it share none with the ids of the first two runs (SC-001, SC-002)
- [x] T003 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.ws_event_ids_per_run no. 540 Passed) In `src/workspace/store.cpp`, `pinnedRunOrdinal` asks for all events; the comment in `include/midigenesis/workspace/store.h` says so

## Phase 3: User Story 2 - everyday songs are unchanged (P1)

**Goal**: FR-002, FR-003. **Independent test**: the same

- [x] T004 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.ws_event_ids_per_run no. 540 Passed) In `tests/core_standalone/ws_event_ids_per_run_check.cpp`: the older checks stay as they are (SC-003); an error of the reader is passed on

## Phase 4: Polish

- [x] T005 (red at b4e46ca178 with the reader header of 5dec929a13: C:/GIT/MidiGenesis-tmp/closeout/red-MG-5341-b4e46ca178.log, sha256 a75db98a47: core.ws_event_ids_per_run Failed at both long-history checks; green in gate 37, run 20261231T091106Z at 68740bde79, C:/GIT/MidiGenesis-tmp/evidence-backup-g37/test-product.log, sha256 78a706ac24: core.ws_event_ids_per_run no. 542, core.damage_context no. 701 and the other tests of the quickstart's pattern Passed; independent reader: met, C:/GIT/MidiGenesis-tmp/closeout/reads-low-1-fixed-1231.md, section MG-5341, sha256 7a7634b9c5, read at 8bac560fe5) Build and run the tests of quickstart.md: red on the test commit (`b4e46ca178` plus the missing `};` in `tests/core_standalone/pass_through_reader.h`; alone it does not compile), green at the tip (SC-004). Whoever builds the branch does this

## Dependencies

T001 → T002 → T003. T004 beside T002. T005 last.

## Implementation strategy

One line of repair; both stories are delivered together.
