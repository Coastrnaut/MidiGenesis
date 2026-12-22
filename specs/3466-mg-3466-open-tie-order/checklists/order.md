# Stated Order Checklist: MG-3466

**Purpose**: Unit tests for the requirements of the seven stated orders
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met.

## Completeness

- [ ] CHK001 - Does each of the seven sites have exactly one stated rule (stable with reason, or a completed key)? [Completeness, Spec §FR-001..FR-006]
- [ ] CHK002 - Is the reason why the input order is right given for each stable site? [Completeness, Spec §FR-001, FR-004, FR-005]
- [ ] CHK003 - Is it stated why each completed key never ties, or ties only on equal values? [Completeness, research R2]

## Clarity and Consistency

- [ ] CHK004 - Are "first" and "last" of tied notes defined against the input order? [Clarity, Spec §US1 scenarios 4-5]
- [ ] CHK005 - Is "more than 32 equal elements" given a concrete planted size? [Clarity, Clarifications]
- [ ] CHK006 - Do the spec, data model and contract name the same key fields for each site? [Consistency]

## Acceptance and Coverage

- [ ] CHK007 - Does each site have a planted test with an independently written expectation? [Coverage, Spec §FR-008]
- [ ] CHK008 - Is the cross-platform claim tied to a named check (the same test in three CI jobs)? [Measurability, Spec §SC-002]
- [ ] CHK009 - Is the handling of changed goldens defined (old hash, new hash, reason; experiment outputs never regenerated)? [Coverage, Spec §FR-009, Assumptions]

## Scope and Dependencies

- [ ] CHK010 - Is the eighth open tie (MG-3607) stated as out of scope? [Scope, Spec §Edge Cases]
- [ ] CHK011 - Is the relation to MG-2769 and its review list stated? [Dependency, Spec header, FR-007]
- [ ] CHK012 - Is the "not allocated" wording rule (AC-4) a requirement? [Completeness, Spec §FR-007]

## Notes

- `/speckit-implement` reads this state; it does not change the markers.
