# Partial Overlap Requirements Checklist: MG-1626

**Purpose**: Unit tests for the requirements on partial overlaps in region merges
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 Are all item kinds that can partly overlap (notes, chords, sections) covered, with when each is in scope? [Completeness, Spec §FR-001] (met: FR-001: notes always, chords and sections when in scope)
- [x] CHK002 Is "changed by the alternative" defined against a named version? [Completeness, Spec §FR-001] (met: FR-001: differs from the current version)

## Requirement Clarity

- [x] CHK003 Is "partly overlaps" defined with a span rule for each kind? [Clarity, Spec §FR-001, Clarifications] (met: Clarifications: note start plus length (at least 1 tick), chord duration, section bars)
- [x] CHK004 Is the name and reason of each left-out entry defined? [Clarity, Spec §FR-002] (met: FR-002: note:<id>, chord:<tick>, section:<bar>, reason partial_overlap)

## Requirement Consistency

- [x] CHK005 Is "never truncated" consistent between items starting inside and items starting before? [Consistency, Spec §FR-003, Clarifications] (met: FR-003 inside items whole; Clarifications partly overlapping items left out whole, never cut)
- [x] CHK006 Does the smallest-reading paragraph agree with the ledger's single AC? [Consistency, Spec §Input] (met: Input paragraph: finds partial matches, never truncates silently)

## Scenario and Edge Coverage

- [x] CHK007 Are unchanged overlapping items, moved starts and out-of-scope tracks covered? [Coverage, Spec §Scenario 4, Edge Cases] (met: Scenario 4 unchanged items; Edge Cases moved start and out-of-scope track)
- [x] CHK008 Is the whole-song merge case covered? [Edge Case, Spec §Edge Cases] (met: Edge Cases: whole-song merge names nothing new)

## Dependencies and Constraints

- [x] CHK009 Are stored versions, committed merges and today's staged results stated as unchanged? [Consistency, Spec §FR-004, SC-003] (met: FR-004 and SC-003)
- [x] CHK010 Are song kinds, offline, no spend and no metric rows stated? [Assumption] (met: Assumptions: workspace songs, offline, no spend, no metric rows)

## Notes

- `/speckit-implement` reads this state; it never changes the markers.
