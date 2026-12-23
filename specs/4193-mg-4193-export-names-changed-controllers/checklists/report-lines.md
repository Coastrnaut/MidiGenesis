# Requirements Quality Checklist: MG-4193 export lines of limited values

**Purpose**: Unit tests for the requirements of MG-4193 (value ranges, lines, readers, byte identity, cap, planted cut)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means a reader who did not write the spec judged the item met. `/speckit-implement` reads these boxes and never changes them.

## Requirement Completeness

- [ ] CHK001 Is a range stated for every kind of value the writer puts in a file (controller number and value, program, both pressures, pitch bend, velocity, release velocity)? [Completeness, Spec §FR-001]
- [ ] CHK002 Is every part of a line stated (track number and name, kind, controller number or note, tick, position, song value, written value)? [Completeness, Spec §FR-002, Clarifications]
- [ ] CHK003 Are the readers that must show the lines named, including the drop report? [Completeness, Spec §FR-003]
- [ ] CHK004 Is the evidence of the present fault (the base run, its file and values) named so that AC-1 can be checked? [Completeness, Spec §Background]

## Requirement Clarity

- [ ] CHK005 Is "limited" defined as the nearest value inside the range, with the bounds given per kind? [Clarity, Spec §FR-001]
- [ ] CHK006 Is the release velocity rule for 0 (not set) and for values below 0 stated without a choice left open? [Clarity, Spec §FR-001, US2/AC3]
- [ ] CHK007 Is the position's form (bar.beat.tick, 1-based or 0-based) stated? [Clarity, Spec §FR-002]

## Requirement Consistency

- [ ] CHK008 Do the written values in User Story 1 (pressure 300 gives 127, bend 9000 gives 8191) agree with the ranges of FR-001? [Consistency, Spec §US1, §FR-001]
- [ ] CHK009 Do the Clarifications' line form and the item count rule agree with FR-004 (valid songs print and count nothing new)? [Consistency, Spec §Clarifications, §FR-004]
- [ ] CHK010 Is the choice to limit rather than refuse stated once and consistent with AC-2 of the ledger? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK011 Is byte identity of valid songs measurable against a named base value? [Measurability, Spec §SC-002, US3/AC1]
- [ ] CHK012 Is the planted seven-bit cut stated with the value it would give, so that its rejection can be measured? [Measurability, Spec §US1/AC3, §FR-006]

## Edge Case Coverage

- [ ] CHK013 Is the cap on lines (100 per file and one count line) stated with the wording of the count line? [Edge Case, Spec §FR-005, Clarifications]
- [ ] CHK014 Are values reaching the writer only from songs in memory (velocity, keys) addressed, and are note keys explicitly left out with a reason? [Coverage, Spec §Assumptions]
- [ ] CHK015 Is the exit code of an export with limited values stated? [Edge Case, Spec §Edge Cases]

## Dependencies & Assumptions

- [ ] CHK016 Is the overlap with the parallel export work on the same report (MG-4195's muted parts, MG-4123's lyrics) addressed? [Dependency, Gap]
