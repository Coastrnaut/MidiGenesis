# Difference Requirements Checklist: MG-3494 Note difference after reject or undo

**Purpose**: Unit tests for the requirements writing of MG-3494
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion met, not that it is built.
`/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [x] CHK001 - Are the three lists and their order defined? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the two versions compared defined for undo, redo and reject? [Completeness, Spec §Clarifications]
- [x] CHK003 - Is "changed" defined by named fields? [Clarity, Spec §FR-004]

## Requirement Clarity

- [x] CHK004 - Is "separate code" for the comparison defined well enough to judge independence? [Clarity, Spec §FR-005]
- [x] CHK005 - Is "without effect" for a rejected proposal defined? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK006 - Do FR-004 (five fields) and the Edge Cases (articulation/motif) agree? [Consistency]
- [x] CHK007 - Is the reject list ("what was turned down") consistent with the song being unchanged? [Consistency, Spec §FR-002]

## Acceptance Criteria Quality

- [x] CHK008 - Do both acceptance criteria have a named test and planted case? [Measurability, Spec §FR-005]
- [x] CHK009 - Are SC-001..SC-003 countable? [Measurability]

## Scenario and Edge Case Coverage

- [x] CHK010 - Is redo covered? [Coverage, Spec §Edge Cases]
- [x] CHK011 - Is a version with no earlier version (first version) covered? [Gap]
- [x] CHK012 - Is reading a difference for a proposal that is still pending or accepted covered? [Gap]

## Non-Functional and Scope

- [x] CHK013 - Is read-only / no provider / Qt-free stated? [Spec §FR-006]
- [x] CHK014 - Is the studio display marked as a split? [Spec §Assumptions]

## Notes

- Review 2026-12-22: 14/14 ticked after fixes. CHK004: FR-005 defines "separate code" (shares no difference code;
  the whole-version comparison). CHK011/CHK012: first-version and not-rejected refusals added to Edge Cases.
