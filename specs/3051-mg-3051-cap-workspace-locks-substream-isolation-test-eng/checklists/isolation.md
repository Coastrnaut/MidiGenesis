# Regeneration Isolation Requirements Checklist (MG-3051)

**Purpose**: Unit tests for the requirements of the regeneration stream isolation test
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it says nothing about implementation.

## Rename and comparison

- [ ] CHK001 - Is "rename" scoped (track names, section names, which arms)? [Clarity, Spec §FR-001, Clarifications]
- [ ] CHK002 - Is "same notes" defined by the fields compared and the order, with ids excluded? [Clarity, Clarifications]
- [ ] CHK003 - Are the edge cases (a name another track had before, case-only rename) covered by a stated case? [Coverage, Spec §Edge Cases]
- [ ] CHK004 - Is the number of rename cases in the success criteria consistent with the cases planned? [Consistency, Spec §SC-001]

## Reseed and isolation

- [ ] CHK005 - Is "changes them" made checkable (at least one note differs; the first seed restores the notes)? [Measurability, Spec §FR-002]
- [ ] CHK006 - Is the arm in which isolation must hold stated? [Clarity, Spec §FR-003]
- [ ] CHK007 - Is the risk of a deterministic engine making the reseed case vacuous addressed? [Assumption, Spec §FR-002]

## Planted rejection and product guard

- [ ] CHK008 - Is the planted name-keyed variant defined so the oracle must fail on it? [Measurability, Spec §FR-004, Clarifications]
- [ ] CHK009 - Is it stated what happens if the test finds a name dependence, and that stored projects stay unchanged? [Completeness, Spec §FR-005, Edge Cases]
- [ ] CHK010 - Is the route under test named and the MGL route excluded with a reason? [Scope, Spec §Assumptions]
