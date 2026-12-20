# Form Inference Requirements Checklist: MG-2029

**Purpose**: Unit tests for the requirements of the form inference reading
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item satisfied; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is the unit of comparison defined for songs with and without sections? [Completeness, Spec §FR-001, §Edge Cases]
- [ ] CHK002 - Is the repeat rule stated with a numeric similarity threshold and a transposition range? [Clarity, Spec §FR-002]
- [ ] CHK003 - Is the evidence floor that excludes a held pedal stated as a number? [Clarity, Spec §FR-003]
- [ ] CHK004 - Is the letter assignment order defined so readings are comparable up to renaming? [Completeness, Spec §FR-004]
- [ ] CHK005 - Are the reading's fields listed (start bar, bars, letter, repeated unit, transposition, similarity)? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK006 - Is "match up to renaming" defined (same letter sequence after relabelling in order of first appearance)? [Clarity, Spec §US1]
- [ ] CHK007 - Is the set of planted forms and how the 50 fixtures vary (transposed repeats, small changes, pedals, drums) described? [Clarity, Spec §US1, §Assumptions]
- [ ] CHK008 - Is the onset grid stated? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [ ] CHK009 - Do the held-pedal scenarios (US4) agree with the evidence floor rule (FR-003)? [Consistency]
- [ ] CHK010 - Does the transposition clarification (one shift per unit) agree with FR-002 and US2? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK011 - Is the 45 of 50 bar tied to a named test with a fixed seed so results repeat? [Measurability, Spec §SC-001]
- [ ] CHK012 - Is the CHART byte-identity requirement checkable (no metric code touched)? [Measurability, Spec §FR-006, §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are empty sections, unequal lengths and notes sounding across a boundary covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 - Are drum and percussion parts excluded explicitly, with the reason? [Coverage, Spec §Edge Cases]
- [ ] CHK015 - Is a repeat with small changes covered with a stated tolerance? [Edge Case, Spec §Edge Cases]

## Non-Functional

- [ ] CHK016 - Are determinism and read-only behaviour required? [Spec §FR-005]
- [ ] CHK017 - Is the Qt-free constraint respected by the planned location? [Constitution, plan.md]

## Dependencies & Assumptions

- [ ] CHK018 - Is the dependency on trusted section boundaries (not inferred) stated with its later owner? [Assumption, Spec §Clarifications]
- [ ] CHK019 - Is it stated that the fixtures are generated in the test, not taken from a corpus? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
