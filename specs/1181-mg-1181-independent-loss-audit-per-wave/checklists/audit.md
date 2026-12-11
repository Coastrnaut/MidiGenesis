# Audit Requirements Quality Checklist: Independent loss audit per wave

**Purpose**: Unit tests for the requirements of MG-1181 (obligation completeness, mapping rules, auditor independence,
signature integrity, no deletion)
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer (the lead at merge) found the requirement-writing criterion met; it does not
mean implementation is done.

## Requirement Completeness

- [ ] CHK001 - Are all obligation kinds that an audit must list named? [Completeness, Spec §FR-002]
- [ ] CHK002 - Are all allowed mappings and the fields each one needs specified? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is every wave kind that needs an audit named, including the release check? [Completeness, Spec §FR-001]
- [ ] CHK004 - Are the signature fields and the exact statement wording specified? [Completeness, Spec §FR-004]
- [ ] CHK005 - Is the finding code for each failure kind listed? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK006 - Is "writer" defined by named record fields rather than by judgement? [Clarity, Spec §FR-005]
- [ ] CHK007 - Is the mechanical obligation rule (which lines count) stated in plain words? [Clarity, Spec §FR-002]
- [ ] CHK008 - Is "material" (AC-021) narrowed to the listed kinds, so the audit is finite? [Clarity, Spec §FR-002]
- [ ] CHK009 - Is "successor id exists" defined by where the check looks? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK010 - Do spec, data model and CLI contract use the same field names and codes? [Consistency]
- [ ] CHK011 - Is the split from MG-1126 (counting) stated consistently in spec and plan? [Consistency, Spec §FR-009]
- [ ] CHK012 - Are the wave file locations consistent with MG-1125 and MG-1180? [Consistency, Dependency]

## Acceptance Criteria Quality

- [ ] CHK013 - Does SC-003 count exactly the failure kinds listed in FR-006? [Measurability, Spec §SC-003]
- [ ] CHK014 - Can each success criterion be read from the check's output or a diff? [Measurability]

## Scenario and Edge Case Coverage

- [ ] CHK015 - Are rolled-back waves, move-only waves and an empty wave set covered? [Coverage, Spec Edge Cases]
- [ ] CHK016 - Is a reworded obligation's meaning note required and defined (AC-022)? [Coverage, Spec Edge Cases]

## Non-Functional Requirements

- [ ] CHK017 - Are exit codes, the time bound and the read-only and holdout rules stated? [Non-Functional, Spec §FR-008]

## Dependencies and Assumptions

- [ ] CHK018 - Are the start conditions and the MG-1180 dependency stated? [Assumption]
- [ ] CHK019 - Is the need for consistent session names recorded as an assumption with its consequence? [Assumption]

## Notes

- `/speckit-implement` reads checklist state and never changes markers.
