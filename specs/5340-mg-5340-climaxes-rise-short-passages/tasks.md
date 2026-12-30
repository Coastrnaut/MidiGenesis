---
description: "Task list for MG-5340: the description says at which lengths a climax does not rise"
---

# Tasks: "Each climax higher than the last" holds, or the words say where it does not

**Input**: `specs/5340-mg-5340-climaxes-rise-short-passages/` (spec.md, plan.md, research.md, quickstart.md)

**Tests**: required and first. The commit with the test stands before the commit with the new text.

**Boxes**: this branch does not build. A box is ticked only from a build or test log, with its path (tick rule of 2026-12-26).

## Phase 1: User Story 1 - the description is true (P1)

**Goal**: FR-001 to FR-004. **Independent test**: `test_narrative_energy`

- [ ] T001 [US1] Test first, in `tests/unit/test_narrative_energy.cpp`: every length from 4 to 64 bars with two and with three climaxes; a step is missing only at 4 (two) and at 4 to 8 and 10 (three), and the description says these lengths (SC-001)
- [ ] T002 [US1] The new description in `src/generators/narrative_energy.cpp`
- [ ] T003 [US1] The amendment `specs/245-mg-245-narrative-energy-planning/amendments/001.md`

## Phase 2: Polish

- [ ] T004 Renew the generated `tests/resources/generated/reference/catalog/strategies.md`: only the line with this description may change. The lead does this after the build
- [ ] T005 Build and run the tests of quickstart.md: red on the test commit, green at the tip (SC-002). Whoever builds the branch does this

## Dependencies

T001 → T002 → T004 → T005. T003 at any time.

## Implementation strategy

One story, delivered at once.
