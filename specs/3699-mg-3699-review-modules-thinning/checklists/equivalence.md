# Equivalence Requirements Checklist: MG-3699 review-module helpers

**Purpose**: Review the quality of the equivalence requirements (byte identity, error parity, key order, kept-in-Python
completeness, hashed files untouched) before tasks and implementation.
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is every moved helper named with its module, so the moved set is closed? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the return type of every moved helper, including in-place updates, specified? [Completeness, Spec §FR-002]
- [x] CHK003 - Are the error kinds each wrapper must raise listed, including the non-ValueError ones? [Completeness, Spec §FR-003]
- [x] CHK004 - Does the kept-in-Python table give a reason for every remaining function of the four modules? [Completeness, Spec §Kept in Python]
- [x] CHK005 - Are the constants the moved helpers read assigned a single home? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK006 - Is "byte-identical" defined against a named base revision and a named comparison form? [Clarity, Spec §FR-005]
- [x] CHK007 - Are the masked fields of the planted run named rather than described loosely? [Clarity, Spec §FR-006]
- [x] CHK008 - Is key-order handling for copied input objects specified, not left implicit? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK009 - Is the "hashed files untouched" rule consistent between FR-006, the Assumptions and the clarifications (call helper not placed in review_evidence.py)? [Consistency, Spec §FR-006, §Clarifications]
- [x] CHK010 - Is the slice boundary with MG-3697 and MG-3698 stated consistently in the input and assumptions? [Consistency]

## Acceptance Criteria Quality

- [x] CHK011 - Are SC-001..SC-005 each objectively measurable? [Measurability, Spec §SC]
- [x] CHK012 - Is the line-count goal stated as a number with its scope (which files)? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are Python number, equality, truth, floor-division and modulo rules covered where results depend on them? [Coverage, Spec §Edge Cases]
- [x] CHK014 - Are the cases not reproduced listed explicitly as limits? [Coverage, Spec §Edge Cases]
- [x] CHK015 - Is server failure behaviour (no silent fallback) specified? [Exception Flow, Spec §Edge Cases]
- [x] CHK016 - Do the planted cases required by FR-005 include ties, empty inputs and every require and missing-key path? [Coverage, Spec §FR-005]

## Dependencies & Assumptions

- [x] CHK017 - Is the dependency on MG-3696's fixture (still passing after the header move) stated? [Dependency, Spec §FR-007]
- [x] CHK018 - Is the assumption that review-serve is already running per process documented? [Assumption]

## Notes

- `/speckit-implement` reads these markers; it does not change them.
