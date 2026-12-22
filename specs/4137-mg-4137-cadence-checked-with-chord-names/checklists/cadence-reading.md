# Cadence Reading Requirements Checklist: MG-4137

**Purpose**: Requirements quality for reading a cadence goal from chord names in validate and effects
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it says nothing about the code.

## Requirement Completeness

- [ ] CHK001 Is the rule that turns a chord name into a degree of the key stated, including minor keys? [Completeness, Spec §Assumptions]
- [ ] CHK002 Is "the key in force at the goal bar" defined for plans with key changes? [Completeness, Spec §FR-001]
- [ ] CHK003 Are all reasons a goal is "not checked" listed (chord off the key, no key, no chord before it)? [Completeness, Spec §FR-004]
- [ ] CHK004 Are the structured (JSON) fields for the goal state named? [Gap, Plan contract]

## Requirement Clarity

- [ ] CHK005 Is "the same finding" defined as the same code and the same message form? [Clarity, Spec §FR-002]
- [ ] CHK006 Is the exact effects wording for a goal not checked given? [Clarity, Spec §US3]
- [ ] CHK007 Is "as planned" defined by both conditions (goal met and chords heard)? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK008 Do the clarification on effects stopping on the check and US1 scenario 3 say the same? [Consistency, Spec §Clarifications]
- [ ] CHK009 Does FR-006 (numerals unchanged) agree with the shared reading used for names? [Consistency, Spec §FR-006]
- [ ] CHK010 Does the effect on a cadence without an approach chord appear in the spec, not only in research? [Consistency, Research R4]

## Acceptance Criteria Quality

- [ ] CHK011 Does each ledger AC map to a story and a measurable SC? [Traceability, Spec §SC-001..004]
- [ ] CHK012 Is the set of "committed plans" for SC-004 named so it can be counted? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK013 Are mixed spelling, slash chords, secondary dominants by name and short goal bars covered? [Coverage, Spec §Edge Cases]
- [ ] CHK014 Is the case of a chord name that does not parse at all assigned to an existing rule? [Edge Case, Spec §Edge Cases]

## Dependencies and Assumptions

- [ ] CHK015 Is the reason for using repository plans instead of the owner's 28 stated? [Assumption, Spec §Assumptions]
- [ ] CHK016 Are the frozen items (grammar, codes, instrumentForTrack) named as untouched? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
