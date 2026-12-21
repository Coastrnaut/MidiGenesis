# Rule Report Requirements Quality Checklist: Engine rule report

**Purpose**: Unit tests for the requirements of MG-2128 (labels, guarantees, per-rule measurement, validator, consistency)
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion met; it says nothing about implementation progress.

## Requirement Completeness

- [x] CHK001 Is every rule in the set named with an id, level and guarantee? [Completeness, Spec §FR-001]
- [x] CHK002 Are the three reported numbers per rule (checked, violations, rate) defined? [Completeness, Spec §FR-002]
- [x] CHK003 Is it stated which rules apply to drum and percussion engines? [Completeness, Spec §US1, §FR-001]
- [x] CHK004 Are the validator's refusal conditions listed? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK005 Is the condition under which the register rule is guaranteed quantified (11 semitones, pitched role)? [Clarity, Spec §FR-001]
- [x] CHK006 Is "checked" defined for each rule, including the strong-beat and overlap rules? [Clarity, Spec §FR-001, §Clarifications]
- [x] CHK007 Is the rate defined when nothing was checked? [Clarity, Spec §FR-002]
- [x] CHK008 Is "a render" defined? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK009 Do the spec's validator conditions and the contract's refusal codes cover the same cases? [Consistency, Spec §FR-004, contracts/engine-rules.md]
- [x] CHK010 Is the guaranteed set in the spec consistent with what the registry actually enforces (research R1)? [Consistency, Spec §FR-001]

## Acceptance Criteria Quality

- [x] CHK011 Are the planted counts (2 of 8 scale, 1 of 8 register) exact and checkable? [Measurability, Spec §US2, §SC-003]
- [x] CHK012 Is each acceptance failure mode (no label, unmeasured guarantee, total only) mapped to a planted case? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK013 Are empty renders, chordless contexts, refused inputs and unknown scales addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [x] CHK014 Are unchanged engine outputs and fingerprints required? [Non-Functional, Spec §FR-005]
- [x] CHK015 Are determinism and the Qt-free core stated? [Non-Functional, Spec §FR-006]
- [x] CHK016 Are later parts (engine-specific rules, surfaces) declared out of scope? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
