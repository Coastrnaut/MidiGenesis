# Cadence Reading Requirements Checklist: MG-4137

**Purpose**: Requirements quality for reading a cadence goal from chord names in validate and effects
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 Is the rule that turns a chord name into a degree of the key stated, including minor keys? [Completeness, Spec §Assumptions] (note: Assumptions: degree on the key's scale, raised leading tone in minor = degree 7)
- [x] CHK002 Is "the key in force at the goal bar" defined for plans with key changes? [Completeness, Spec §FR-001] (note: FR-001 + US2 scenario 2: the key in force at the goal bar, modulations included)
- [x] CHK003 Are all reasons a goal is "not checked" listed (chord off the key, no key, no chord before it)? [Completeness, Spec §FR-004] (note: FR-004 lists off-key chord and no key; FR-008 (added) the missing approach)
- [x] CHK004 Are the structured (JSON) fields for the goal state named? [Gap, Plan contract] (note: fixed: FR-007 added, names goal and goal_reason)

## Requirement Clarity

- [x] CHK005 Is "the same finding" defined as the same code and the same message form? [Clarity, Spec §FR-002] (note: FR-002: same code, chords as written, same wording)
- [x] CHK006 Is the exact effects wording for a goal not checked given? [Clarity, Spec §US3] (note: fixed: FR-007 gives the exact text)
- [x] CHK007 Is "as planned" defined by both conditions (goal met and chords heard)? [Clarity, Spec §FR-003] (note: FR-003: compared and matched and heard as planned)

## Requirement Consistency

- [x] CHK008 Do the clarification on effects stopping on the check and US1 scenario 3 say the same? [Consistency, Spec §Clarifications] (note: US1 scenario 3 was rewritten in clarify to 'stops on the plan check'; agrees)
- [x] CHK009 Does FR-006 (numerals unchanged) agree with the shared reading used for names? [Consistency, Spec §FR-006] (note: FR-006 + plan R3: the numeral rule is the one classifier, names only add a reading step)
- [x] CHK010 Does the effect on a cadence without an approach chord appear in the spec, not only in research? [Consistency, Research R4] (note: fixed: FR-008 added to the spec)

## Acceptance Criteria Quality

- [x] CHK011 Does each ledger AC map to a story and a measurable SC? [Traceability, Spec §SC-001..004] (note: AC-1 US1/SC-001, AC-2 US2/SC-002, AC-3 US3/SC-003, AC-4 US4/SC-004) (2026-12-30, closeout/reads-g22-c.md: each AC has its story and a counted SC)
- [x] CHK012 Is the set of "committed plans" for SC-004 named so it can be counted? [Measurability, Spec §SC-004] (note: SC-004 names the file with the 21 tracked plans) (2026-12-30, closeout/reads-g22-c.md: met with the replacement sentences of that report, now in SC-004 and User Story 4; the file has 21 rows, 19 with exit 0 and 2 with exit 5)

## Scenario and Edge Case Coverage

- [x] CHK013 Are mixed spelling, slash chords, secondary dominants by name and short goal bars covered? [Coverage, Spec §Edge Cases] (note: Edge Cases list all four)
- [x] CHK014 Is the case of a chord name that does not parse at all assigned to an existing rule? [Edge Case, Spec §Edge Cases] (note: Edge Cases: the existing unknown-chord rule reports it)

## Dependencies and Assumptions

- [x] CHK015 Is the reason for using repository plans instead of the owner's 28 stated? [Assumption, Spec §Assumptions] (note: Assumptions: owner's song folders are not opened (FAULT-BRIEF))
- [x] CHK016 Are the frozen items (grammar, codes, instrumentForTrack) named as untouched? [Dependency, Spec §Assumptions] (note: Assumptions: no grammar/schema change, no new code, instrumentForTrack untouched) (2026-12-30, closeout/reads-g22-c.md: Assumptions, third point)

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
