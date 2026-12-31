---
description: "Task list for MG-5340: the description says at which lengths a climax does not rise"
---

# Tasks: "Each climax higher than the last" holds, or the words say where it does not

**Input**: `specs/5340-mg-5340-climaxes-rise-short-passages/` (spec.md, plan.md, research.md, quickstart.md)

**Tests**: required and first. The commit with the test stands before the commit with the new text.

**Boxes**: this branch does not build. A box is ticked only from a build or test log, with its path (tick rule of 2026-12-26).

## Phase 1: User Story 1 - the description is true (P1)

**Goal**: FR-001 to FR-004. **Independent test**: `test_narrative_energy`

- [x] T001 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_narrative_energy no. 1403 Passed) Test first, in `tests/unit/test_narrative_energy.cpp`: every length from 4 to 64 bars with two and with three climaxes; a step is missing only at 4 (two) and at 4 to 8 and 10 (three), and the description says these lengths (SC-001)
- [x] T002 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: narrative_energy.cpp:300; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_narrative_energy no. 1403 Passed) The new description in `src/generators/narrative_energy.cpp`
- [x] T003 [US1] (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: the amendment names ruling 532) The amendment `specs/245-mg-245-narrative-energy-planning/amendments/001.md`

## Phase 2: Polish

- [x] T004 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: strategies.md:542, fingerprint unchanged; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_catalog no. 1295 Passed) Renew the generated `tests/resources/generated/reference/catalog/strategies.md`: only the line with this description may change. The lead does this after the build
- [x] T005 (independent reader: C:/GIT/MidiGenesis-tmp/closeout/reads-494-b.md, sha256 edaf57e0d3; gate 38, run 20261231T112840Z, no. 1411 and 1303 Passed) Build and run the tests of quickstart.md: red on the test commit, green at the tip (SC-002). Whoever builds the branch does this (decision 494: judged by the reader's report reads-494-b.md; no red run seen)

## Dependencies

T001 → T002 → T004 → T005. T003 at any time.

## Implementation strategy

One story, delivered at once.
