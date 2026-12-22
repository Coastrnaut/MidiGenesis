# Stale Promote Requirements Checklist: MG-1634

**Purpose**: Unit tests for the requirements on refusing a promote with a stale base
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 Are both promote routes named? [Completeness, Spec §FR-001]
- [ ] CHK002 Is "nothing written" defined in countable terms? [Completeness, Spec §FR-002]

## Requirement Clarity

- [ ] CHK003 Is "stale" defined (what the base is compared against)? [Clarity, Spec §FR-001]
- [ ] CHK004 Is the AC's test name fixed despite the ledger giving only a prefix? [Clarity, Smallest testable reading, Clarifications]

## Requirement Consistency

- [ ] CHK005 Do FR-004 ("cover both routes") and the clarification on one name over two routes agree? [Consistency, Spec §FR-004, Clarifications]
- [ ] CHK006 Does the On main paragraph agree with the Assumptions on product changes? [Consistency]

## Scenario and Edge Coverage

- [ ] CHK007 Is the recovery (retry with the new base) covered? [Coverage, Scenario 3, §FR-003]
- [ ] CHK008 Are a missing base and another branch's base covered? [Coverage, Edge Cases]

## Dependencies and Constraints

- [ ] CHK009 Is the merge of CAP-0228 AC-5 into CAP-0254 AC-1 recorded? [Assumption]
- [ ] CHK010 Are song kinds, offline, no model and no spend stated? [Assumption]

## Notes

- `/speckit-implement` reads this state; it never changes the markers.
