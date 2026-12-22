# Difference Requirements Checklist: MG-3494 Note difference after reject or undo

**Purpose**: Unit tests for the requirements writing of MG-3494
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion met, not that it is built.
`/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [ ] CHK001 - Are the three lists and their order defined? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are the two versions compared defined for undo, redo and reject? [Completeness, Spec §Clarifications]
- [ ] CHK003 - Is "changed" defined by named fields? [Clarity, Spec §FR-004]

## Requirement Clarity

- [ ] CHK004 - Is "separate code" for the comparison defined well enough to judge independence? [Clarity, Spec §FR-005]
- [ ] CHK005 - Is "without effect" for a rejected proposal defined? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK006 - Do FR-004 (five fields) and the Edge Cases (articulation/motif) agree? [Consistency]
- [ ] CHK007 - Is the reject list ("what was turned down") consistent with the song being unchanged? [Consistency, Spec §FR-002]

## Acceptance Criteria Quality

- [ ] CHK008 - Do both acceptance criteria have a named test and planted case? [Measurability, Spec §FR-005]
- [ ] CHK009 - Are SC-001..SC-003 countable? [Measurability]

## Scenario and Edge Case Coverage

- [ ] CHK010 - Is redo covered? [Coverage, Spec §Edge Cases]
- [ ] CHK011 - Is a version with no earlier version (first version) covered? [Gap]
- [ ] CHK012 - Is reading a difference for a proposal that is still pending or accepted covered? [Gap]

## Non-Functional and Scope

- [ ] CHK013 - Is read-only / no provider / Qt-free stated? [Spec §FR-006]
- [ ] CHK014 - Is the studio display marked as a split? [Spec §Assumptions]

## Notes

- Reviewed in a separate step after generation.
