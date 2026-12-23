# Run-result Requirements Checklist: An offline auto run lists the novelty of every song it kept

**Purpose**: Check that the requirements for the kept-song row, the unchanged results elsewhere, the decision test and
the planted faults are complete, clear and testable before implementation.
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means a reviewer who did not write the spec judged the item met by the written requirements. It does
not mean the work is done. `/speckit-implement` reads these boxes and does not change them.

## Requirement Completeness

- [x] CHK001 - Are all ways a run can end before its first selection (satisfied, plan faults only, a stop rule, a closed session, refused repairs) covered by the requirement for the kept-song row? [Completeness, Spec §FR-001, Edge Cases] (right, rechecks/round3-boxes-m.md: FR-001 "before any selection"; Edge Cases name plan_faults_only, stop rule, refused request, closed session; US1 is satisfied)
- [x] CHK002 - Is every field of the kept-song row named, with the value it takes when novelty is unknown and when the option is off? [Completeness, Spec §FR-001, Clarifications] (right, rechecks/round3-boxes-m.md: FR-001 all six fields, novelty none when unknown or off; Clarifications Q3)
- [x] CHK003 - Are the outputs that must stay byte-identical (decision log, stored songs, draft branch, results without the option, runs with selections) listed explicitly? [Completeness, Spec §FR-002] (right, rechecks/round3-boxes-m.md: FR-002 log, stored songs, draft branch; runs with a selection, without the option, without a kept song)

## Requirement Clarity

- [x] CHK004 - Is "the song the run kept" defined so that a reader can tell which revision it is (the run's final revision)? [Clarity, Spec §US1 scenario 1, Clarifications] (right, rechecks/round3-boxes-m.md: Clarifications Q1 "its draft at the end"; US1 AC1)
- [x] CHK005 - Is "the option changes the decision" stated as observable values (final revision differs on and off; `selection_decided_by_novelty` true only when on)? [Clarity, Spec §US2, SC-002] (right, rechecks/round3-boxes-m.md: US2 AC1-AC2, SC-002)

## Requirement Consistency

- [x] CHK006 - Is the row's meaning consistent with a row of a built archive, including the case where the recurrence guard rejects the song? [Consistency, Spec §Clarifications, Edge Cases] (right, rechecks/round3-boxes-m.md: Clarifications Q5, Edge Cases, a song over the ceiling gives no row as in a built archive)
- [ ] CHK007 - Do the line references in the Background match the revision the Background names, and is the older reference in the Input line marked as the ledger's wording? [Consistency, Spec §Background, Input] (wrong in rechecks/round3-boxes-m.md: the lines fit fb5dd0b012 only; the text names that commit since 2026-12-23; wrong again in its second reading: the question itself still asked for the branch tip; corrected again 2026-12-23, another reader judges it)

## Acceptance Criteria Quality

- [x] CHK008 - Does each ledger AC (AC-1, AC-2, AC-3) map to a requirement and a success criterion with a number or a named value? [Traceability, Spec §FR-003..FR-005, SC-001..SC-002] (right in the second reading of rechecks/round3-boxes-m.md, 2026-12-23: AC-1 FR-001/004 and SC-001; AC-2 FR-005 and SC-002; AC-3 FR-003, Background 3 and SC-004; the core test compares the row's novelty with the measure, auto_novelty_guard_check.cpp:95; first reading wrong: AC-3 had no success criterion)
- [x] CHK009 - Is each planted fault (today's empty list; the option's wiring taken out) named with the result that shows the test catches it? [Measurability, Spec §US1 scenario 4, US2 scenario 3, FR-004, FR-005] (right, rechecks/round3-boxes-m.md: US1 AC4 0 rows, US2 AC3 the first song stays, FR-004, FR-005)

## Dependencies & Assumptions

- [x] CHK010 - Is the comparison with MG-2718 and MG-3885 recorded with its finding (pending, no spec, no code) and the rule that no second measure is added? [Dependency, Spec §Background 3, FR-003] (right, rechecks/round3-boxes-m.md: Background 3; FR-003 no other measure)
- [x] CHK011 - Are the assumptions that the album fixture song is satisfied at once and that the tie script is a mock fixture (no send, 0 USD) stated with where they were shown? [Assumption, Spec §Assumptions] (right, rechecks/round3-boxes-m.md: Assumptions, research.md for the run, Background 2 for the tie; "0 USD, nothing sent")
- [x] CHK012 - Is the MG-1256 text issue (G3, `resample`) kept out of scope with the way it will be handled named? [Scope, Spec §Assumptions] (right, rechecks/round3-boxes-m.md: last assumption, MG-1256's own amendment)

## Notes

- Boxes are left open for a reader who did not write the spec.
