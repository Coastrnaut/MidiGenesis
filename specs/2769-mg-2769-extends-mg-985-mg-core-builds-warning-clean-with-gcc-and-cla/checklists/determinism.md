# Determinism and Evidence Checklist: MG-2769

**Purpose**: Requirements-quality review of the warning, order-site and receipt requirements
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the requirement-quality criterion is met in spec, plan and contracts; it does not mean the
work is done. Evaluated on 2026-12-12 at the lead's request.

## Requirement quality

- [x] CHK001 - Is the scope of "warning-clean" defined (which library, which compilers, what stays non-fatal)? [Clarity, Spec §FR-001, §FR-004, §Clarifications]
- [x] CHK002 - Is the starting number of warnings stated with its source run, so that "0" can be compared? [Measurability, Spec §Background, §SC-001]
- [x] CHK003 - Are the functions and containers that count as an order site listed by name? [Completeness, Spec §FR-005]
- [x] CHK004 - Is each allowed reason for an order site defined, including what happens to a real tie? [Clarity, Spec §FR-006, §Edge Cases]
- [x] CHK005 - Is the rule "a Windows pin or golden never changes" stated for both the warning fixes and the tie fixes? [Consistency, Spec §FR-012, §US1, §Edge Cases]
- [x] CHK006 - Are the cases in which a receipt comparison must refuse listed? [Coverage, Spec §US3 scenario 3, §FR-009]
- [x] CHK007 - Is it stated that all platforms are compared with one pin table? [Completeness, Spec §FR-008]
- [x] CHK008 - Are the limits of the claim written down (the list is no proof, Linux Clang unverified, comparison pending)? [Assumption, Spec §Assumptions, §FR-011]
- [x] CHK009 - Does each ledger criterion AC-1..AC-3 map to a user story? [Traceability, Spec §US1-US3]

## Notes

- Fixed while evaluating: the count of real warning sites left out the report caused by contextual_actions.cpp (7 became
  8, total 273); one pin table for every platform was only an assumption and is now in FR-008.
- `/speckit-implement` reads checklist state but does not modify markers.
