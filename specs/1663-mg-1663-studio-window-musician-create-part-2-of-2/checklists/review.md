# Review Checklist: Three alternatives for chosen bars

**Purpose**: Quality of the requirements: what stays the same, refusals, what the person is told, and whether it can be decided
**Created**: 2026-12-13 with `/speckit-checklist`
**Feature**: [spec.md](../spec.md)

**Note**: An item is ticked when the requirement is well written, not when the work is done.

## Requirement Completeness

- [x] CHK001 Are the smallest, usual and largest number of versions given? [Completeness, Spec §FR-001]
- [x] CHK002 Is it stated what stays when storing fails half-way? [Recovery, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK003 Is "different" defined against the other versions and against the song? [Clarity, Spec §FR-001]
- [x] CHK004 Is it defined which notes belong to the bars? [Clarity, Spec §Clarifications]
- [x] CHK005 Is it clear how bars are counted in the command and in texts? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK006 Do FR-001 (N versions) and the case "the engine has no chance in it" agree? [Consistency, Spec §FR-001, §FR-005]
- [x] CHK007 Does the original task ("extension goes into the selected track") have a requirement? [Traceability, Spec §FR-004]

## Scenario Coverage

- [x] CHK008 Are locked bars, bars beyond the end and a stale version covered? [Coverage, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK009 Is the same result for the same seed decided by a hash? [Measurability, Spec §SC-002]

## Questions added in the run of its own (2026-12-13)

- [x] CHK010 Is it said which key counts for bars after a key change? [Gap, Spec FR-001]
- [x] CHK011 Is it said which engine is used for a part that was not made by an engine? [Gap, Spec Clarifications]
- [x] CHK012 Is it said from which note on two versions count as different: place, length, pitch or loudness? [Clarity, Spec FR-001]

## Notes

Reviewed on 2026-12-13, each item against spec, plan and contracts. CHK006 was open at first: FR-001 now points to FR-005. All others were met as written.

Run of its own on 2026-12-13, every item from the start, against the spec, the contract and the code. CHK010 to CHK012 were open: the contract answers them now, and CHK010 showed a fault in the code (amendment 001). All others are met.
