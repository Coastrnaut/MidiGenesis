# Run-result Requirements Checklist: An offline auto run lists the novelty of every song it kept

**Purpose**: Check that the requirements for the kept-song row, the unchanged results elsewhere, the decision test and
the planted faults are complete, clear and testable before implementation.
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means a reviewer who did not write the spec judged the item met by the written requirements. It does
not mean the work is done. `/speckit-implement` reads these boxes and does not change them.

## Requirement Completeness

- [ ] CHK001 - Are all ways a run can end before its first selection (satisfied, plan faults only, a stop rule, a closed session, refused repairs) covered by the requirement for the kept-song row? [Completeness, Spec §FR-001, Edge Cases]
- [ ] CHK002 - Is every field of the kept-song row named, with the value it takes when novelty is unknown and when the option is off? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK003 - Are the outputs that must stay byte-identical (decision log, stored songs, draft branch, results without the option, runs with selections) listed explicitly? [Completeness, Spec §FR-002]

## Requirement Clarity

- [ ] CHK004 - Is "the song the run kept" defined so that a reader can tell which revision it is (the run's final revision)? [Clarity, Spec §US1 scenario 1, Clarifications]
- [ ] CHK005 - Is "the option changes the decision" stated as observable values (final revision differs on and off; `selection_decided_by_novelty` true only when on)? [Clarity, Spec §US2, SC-002]

## Requirement Consistency

- [ ] CHK006 - Is the row's meaning consistent with a row of a built archive, including the case where the recurrence guard rejects the song? [Consistency, Spec §Clarifications, Edge Cases]
- [ ] CHK007 - Do the line references in the Background match the branch tip, and is the older reference in the Input line marked as the ledger's wording? [Consistency, Spec §Background, Input]

## Acceptance Criteria Quality

- [ ] CHK008 - Does each ledger AC (AC-1, AC-2, AC-3) map to a requirement and a success criterion with a number or a named value? [Traceability, Spec §FR-003..FR-005, SC-001..SC-002]
- [ ] CHK009 - Is each planted fault (today's empty list; the option's wiring taken out) named with the result that shows the test catches it? [Measurability, Spec §US1 scenario 4, US2 scenario 3, FR-004, FR-005]

## Dependencies & Assumptions

- [ ] CHK010 - Is the comparison with MG-2718 and MG-3885 recorded with its finding (pending, no spec, no code) and the rule that no second measure is added? [Dependency, Spec §Background 3, FR-003]
- [ ] CHK011 - Are the assumptions that the album fixture song is satisfied at once and that the tie script is a mock fixture (no send, 0 USD) stated with where they were shown? [Assumption, Spec §Assumptions]
- [ ] CHK012 - Is the MG-1256 text issue (G3, `resample`) kept out of scope with the way it will be handled named? [Scope, Spec §Assumptions]

## Notes

- Boxes are left open for a reader who did not write the spec.
