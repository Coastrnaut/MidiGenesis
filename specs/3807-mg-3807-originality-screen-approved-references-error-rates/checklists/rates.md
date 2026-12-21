# Rates Checklist: Originality screen with approved references and measured error rates

**Purpose**: Check the quality of the requirements on approval, version and error rates before implementation
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement good enough. It does not mean that code exists.

## Requirement Completeness

- [ ] CHK001 Is it stated what happens to the whole run when one reference is not approved? [Completeness, Spec §FR-001]
- [ ] CHK002 Are all parts of the record of a reference listed? [Completeness, Spec §FR-002]
- [ ] CHK003 Is the version defined for a reference that states none? [Completeness, Spec §FR-003]
- [ ] CHK004 Are the kinds and the number of planted pairs listed? [Completeness, Spec §FR-009]
- [ ] CHK005 Are the product outputs that carry the rates named? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK006 Is the rule for "copy" exact enough that two people give each pair the same answer? [Clarity, Spec §Clarifications]
- [ ] CHK007 Is it clear which decision of the detector is counted? [Clarity, Spec §Clarifications]
- [ ] CHK008 Is each denominator defined by itself? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK009 Is the size of a copy consistent with the minimum span of MG-3806? [Consistency, Spec §Clarifications]
- [ ] CHK010 Do "hits must not change" and "new fields in every report" agree? [Consistency, Spec §FR-007, §FR-010]

## Acceptance Criteria Quality

- [ ] CHK011 Can the published counts be checked by a number alone? [Measurability, Spec §FR-008, §SC-003]
- [ ] CHK012 Is there a failure named for each acceptance point of the ledger that a planted case can show? [Measurability, Spec §User Stories]

## Scenario and Edge Case Coverage

- [ ] CHK013 Is a caller's own threshold addressed? [Coverage, Spec §User Story 3]
- [ ] CHK014 Are a run without references, a background list and a bad version addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK015 Is it required that the rates are never shown as rates for real music? [Non-Functional, Spec §FR-006]
- [ ] CHK016 Is it required that kinds of copies the screen misses are part of the pairs? [Non-Functional, Spec §FR-009]
- [ ] CHK017 Is it stated that the product cannot check an approval itself? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
