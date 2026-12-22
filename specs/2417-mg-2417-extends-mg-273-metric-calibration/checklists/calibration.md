# Calibration and reference set Checklist: MG-2417

**Purpose**: Requirements quality for the distribution, the reference set record and the genre-neutral test
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Are all fields of the calibration distribution listed, including the insufficient case? [Completeness, Spec §US1]
- [ ] CHK002 Is the source of the distribution (which calibration profile) stated? [Completeness, Clarifications]
- [ ] CHK003 Is the digest rule fully defined (fields, separator, order, encoding)? [Completeness, Clarifications]
- [ ] CHK004 Is the empty reference set case defined? [Coverage, Spec §US2 s2]
- [ ] CHK005 Are the profiles and styles the genre-neutral test covers enumerated? [Completeness, Clarifications]

## Requirement Clarity

- [ ] CHK006 Is "domain" defined (the style)? [Clarity, Spec §Assumptions]
- [ ] CHK007 Is the refusal without a style named with a code? [Clarity, Spec §US1 s2]
- [ ] CHK008 Is "genre-neutral" stated as a checkable property (one fixed pair per metric across styles and profiles)? [Clarity, Spec §US3]

## Requirement Consistency

- [ ] CHK009 Do the US2 source fields (spec) and the data model's source fields agree? [Consistency]
- [ ] CHK010 Is the compact-output rule consistent with MG-627's compact behaviour? [Consistency, Spec §US1 s3]

## Acceptance Criteria Quality

- [ ] CHK011 Are SC-001..SC-003 checkable on fixed inputs? [Measurability, Spec §SC]
- [ ] CHK012 Is byte-identity without the new options stated for every surface? [Measurability, Spec §FR-004]

## Rulings and Constraints

- [ ] CHK013 Is the CHART boundary stated, with changes to calibration data or ranges routed to research? [Dependency, Spec §FR-005]
- [ ] CHK014 Are offline, Qt-free core and no-registry-row constraints stated? [Constraint, Spec §FR-004]
