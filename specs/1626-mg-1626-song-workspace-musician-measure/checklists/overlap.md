# Partial Overlap Requirements Checklist: MG-1626

**Purpose**: Unit tests for the requirements on partial overlaps in region merges
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 Are all item kinds that can partly overlap (notes, chords, sections) covered, with when each is in scope? [Completeness, Spec §FR-001]
- [ ] CHK002 Is "changed by the alternative" defined against a named version? [Completeness, Spec §FR-001]

## Requirement Clarity

- [ ] CHK003 Is "partly overlaps" defined with a span rule for each kind? [Clarity, Spec §FR-001, Clarifications]
- [ ] CHK004 Is the name and reason of each left-out entry defined? [Clarity, Spec §FR-002]

## Requirement Consistency

- [ ] CHK005 Is "never truncated" consistent between items starting inside and items starting before? [Consistency, Spec §FR-003, Clarifications]
- [ ] CHK006 Does the smallest-reading paragraph agree with the ledger's single AC? [Consistency, Spec §Input]

## Scenario and Edge Coverage

- [ ] CHK007 Are unchanged overlapping items, moved starts and out-of-scope tracks covered? [Coverage, Spec §Scenario 4, Edge Cases]
- [ ] CHK008 Is the whole-song merge case covered? [Edge Case, Spec §Edge Cases]

## Dependencies and Constraints

- [ ] CHK009 Are stored versions, committed merges and today's staged results stated as unchanged? [Consistency, Spec §FR-004, SC-003]
- [ ] CHK010 Are song kinds, offline, no spend and no metric rows stated? [Assumption]

## Notes

- `/speckit-implement` reads this state; it never changes the markers.
