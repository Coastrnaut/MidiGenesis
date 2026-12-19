# Role Screen Facts Requirements Checklist (MG-1599)

**Purpose**: Requirements quality before implementation
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

**Review Ownership**: Mark an item `[x]` only when the reviewer determines the requirements-quality criterion is satisfied.

## Completeness and Clarity

- [x] CHK001 Is the set of roles in the range table defined, including roles that exist only as overrides? [Spec §Clarifications, FR-001]
- [x] CHK002 Is the precedence of range sources stated (override, tuning, usual)? [Spec §Clarifications]
- [x] CHK003 Is "before run" defined as from the run settings alone, before anything is sent? [Spec §FR-002]
- [x] CHK004 Is "runnable" vs "contract-only" tied to a defined property of the 20 role contracts? [Spec §Clarifications, FR-003]
- [x] CHK005 Is "constraint change" defined, with the parts of the difference named? [Spec §Clarifications, FR-004]

## Coverage and Measurability

- [x] CHK006 Are refusals for bad overrides and unknown roles named with codes? [Edge Case, Spec §Edge Cases]
- [x] CHK007 Is the empty-song case specified? [Edge Case]
- [x] CHK008 Is the "no difference" case specified? [Spec §US2]
- [x] CHK009 Are all success criteria counted (3 of 3, 20 of 20, 100%, 4 added)? [Measurability, Spec §SC-001..004]
- [x] CHK010 Is the screen placement boundary stated as an assumption? [Scope, Spec §Assumptions]

## Notes

- Reviewed against spec.md and plan.md.
