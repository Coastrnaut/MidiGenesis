# Requirements Quality Checklist: MG-3320 harmony map from the notes

**Purpose**: Unit tests for the requirements of the notes-only chord map, its non-chord tones and the studio command
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is the source of the heard chord limited explicitly to the pitched notes, excluding the declared chords, plan and section names? [Completeness, Spec §FR-001]
- [x] CHK002 Are all fields of a bar row named? [Completeness, Spec §FR-002]
- [x] CHK003 Are all fields of a non-chord tone named, including how beat and offset are counted? [Completeness, Spec §FR-003, Edge Cases]
- [x] CHK004 Is the command's schema id, side effect and determinism stated? [Completeness, Spec §FR-005, contracts/harmony-notes.md]

## Requirement Clarity

- [x] CHK005 Is "agree" defined by measurable properties (root and pitch-class set)? [Clarity, Clarifications]
- [x] CHK006 Is "the declared chord of a bar" defined (the one sounding at its first tick)? [Clarity, Clarifications]
- [x] CHK007 Is a non-chord tone defined against the bar where the note starts? [Clarity, Spec §FR-003, Edge Cases]

## Requirement Consistency

- [x] CHK008 Do FR-002, the clarifications and the acceptance scenarios use the same agreement rule? [Consistency]
- [x] CHK009 Does the contract's JSON key list match the data model? [Consistency, data-model.md]

## Acceptance Criteria Quality

- [x] CHK010 Is each success criterion a countable outcome on a named planted song? [Measurability, Spec §SC-001..SC-003]
- [x] CHK011 Does SC-004 name the planted-out behaviours each assertion must catch? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK012 Are bars with only drums or no notes covered? [Coverage, Spec §US1 scenario 4]
- [x] CHK013 Are notes spanning bars, empty songs and over-long songs covered? [Edge Cases]
- [x] CHK014 Is the drums exclusion covered for non-chord tones too? [Coverage, Spec §US2 scenario 3]

## Dependencies, Scope and Non-Functional

- [x] CHK015 Are the sibling features MG-3321, MG-3375 and MG-3380 stated as out of scope? [Scope, Background]
- [x] CHK016 Is "no change to existing outputs, goldens, hashes or CHART metrics" stated? [Non-Functional, Spec §FR-006]
- [x] CHK017 Are the passed predecessors named? [Dependency, Assumptions]
- [x] CHK018 Is the treatment of the MG-637 half of the ask stated (unchanged; motivation only)? [Traceability, research.md R5]

## Notes

- Reviewed 2026-12-21 against spec.md, plan.md, research.md, data-model.md and contracts/: all items met after the clarify step.
