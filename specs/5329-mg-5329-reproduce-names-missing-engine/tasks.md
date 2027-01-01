---
description: "Task list for MG-5329: reproduce names a missing engine"
---

# Tasks: `reproduce` names a missing engine

**Input**: `specs/5329-mg-5329-reproduce-names-missing-engine/` (spec.md, plan.md, research.md, data-model.md, contracts/reproduce-answers.md, quickstart.md)

**Tests**: required and first. The commit with the tests stands before the commit with the repair.

**Boxes**: this branch does not build. A box is ticked only from a build or test log, with its path (tick rule of 2026-12-26).

## Phase 1: Setup and foundation

None: both test programs exist.

## Phase 2: User Story 1 - the missing engine is named (P1)

**Goal**: FR-001, FR-004, FR-005. **Independent test**: `core.export.request_keeps_fields`, `backlog.r8_049.ac02`

- [x] T001 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.export.request_keeps_fields no. 1157, cli.reproduce no. 3868, backlog.r8_049.ac01 no. 6245, ac02 no. 3876 Passed) Test first, in `tests/core_standalone/request_fields_check.cpp`: the answer word for word for one missing engine (marked at the export, and unknown only now), for two on three tracks, for seven, for a name with a line break and 200 letters, and for a track without a name; a file that lists an engine this program has is compared (SC-001)
- [x] T002 [P] [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.export.request_keeps_fields no. 1157, cli.reproduce no. 3868, backlog.r8_049.ac01 no. 6245, ac02 no. 3876 Passed) Test first, in `tests/cli/reproduce_answers.cmake`: a copy of the exported song with one unknown engine name gives exit 5, the name, and no word "nondeterministic"

## Phase 3: User Story 2 - an AI song keeps its answer (P1)

**Goal**: FR-002. **Independent test**: the same two

- [x] T003 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.export.request_keeps_fields no. 1157, cli.reproduce no. 3868, backlog.r8_049.ac01 no. 6245, ac02 no. 3876 Passed) In `tests/core_standalone/request_fields_check.cpp`: `llm:`, `neural:` and mock names give the sentence of before, letter for letter, also beside a missing engine and without a request; so does a file with the mark and no reason (SC-002)

## Phase 4: User Story 3 - a song without a request says so (P2)

**Goal**: FR-003. **Independent test**: the same two

- [x] T004 [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.export.request_keeps_fields no. 1157, cli.reproduce no. 3868, backlog.r8_049.ac01 no. 6245, ac02 no. 3876 Passed) Test first, in both files: settings without a request give `no compose request recorded`, also when an engine is not in the catalogue

## Phase 5: The repair

- [x] T005 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.export.request_keeps_fields no. 1157, cli.reproduce no. 3868, backlog.r8_049.ac01 no. 6245, ac02 no. 3876 Passed) In `src/export/package.cpp`, change the order of the questions in `reproduce` and add the helper that makes the sentence; "at most five names, then `and N more`", "cut to 80 bytes at most"
- [x] T006 [P] [US1] (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: docs/cli/README.md:2946-2950) In `docs/cli/README.md`, name the missing engine and the missing request among the reasons for exit 5 (FR-007)

## Phase 6: Polish

- [x] T007 (a reading; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: his own reading of 94e0f7bd7b, only the reason and the list of missing engines change) Read the diff: no export field, exit code, golden song or stored hash changes (FR-006, SC-003)
- [x] T008 (independent reader: C:/GIT/MidiGenesis-tmp/closeout/reads-494-b.md, sha256 edaf57e0d3; gate 38, run 20261231T112840Z, no. 3894, 6270, 1165 and 3886 Passed) Build and run the tests of quickstart.md: red on the test commit, green at the tip (SC-004). Whoever builds the branch does this (decision 494: judged by the reader's report reads-494-b.md; no red run seen)

## Dependencies

T001..T004 before T005. T006 is independent. T008 last.

## Implementation strategy

One repair serves all three stories, so they are delivered together.
