# Status Requirements Quality Checklist: Paused work shown apart from failed composition

**Purpose**: Unit tests for the requirements of MG-1592
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is paused defined by its causes? [Completeness, Spec FR-001]
- [x] CHK002 Are the fields of a section state listed completely, ranges left empty included? [Completeness, Spec FR-003]
- [x] CHK003 Is it stated how parts never asked for after a refusal are counted in a section? [Gap, Spec FR-003]

## Requirement Clarity

- [x] CHK004 Is it clear what the text offers the person, given that a song cannot be resumed? [Clarity, Spec Assumptions]
- [x] CHK005 Is the count for a change that touches several sections defined? [Clarity, Spec Edge Cases]

## Requirement Consistency

- [x] CHK006 Is the mixed case the same in US1 scenario 2, FR-001 and the Clarifications? [Consistency]

## Acceptance Criteria Quality

- [x] CHK007 Can SC-002 be checked by adding up the fields? [Measurability, Spec SC-002]
- [x] CHK008 Does AC-1 have a planted version that must fail? [Measurability, Spec US1]

## Scenario Coverage

- [x] CHK009 Are cancel, step limit and budget each covered? [Coverage, Spec FR-004, FR-005]
- [x] CHK010 Is it stated that showing a status sends nothing? [Coverage, Spec FR-006]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Review 2026-12-12 (feature agent, before analyze): 8 items met as written. CHK002: FR-003 did not name ranges left empty, although SC-002 adds them up; added. CHK003: parts never asked for after a refusal had no place; FR-003 now counts them as failed. Then ticked.
