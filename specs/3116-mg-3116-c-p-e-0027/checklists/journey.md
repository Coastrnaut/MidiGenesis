# Journey Requirements Checklist: MG-3116 Restore a backup, edit one copy: per-place counts

**Purpose**: Unit tests for the requirements writing of MG-3116
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion met, not that it is built.
`/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [ ] CHK001 - Is the identity assumption (restore keeps the song identity) stated and backed by a source? [Assumption, Spec §Assumptions]
- [ ] CHK002 - Are both text and JSON list outputs required to carry the counts? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the expected number of places (exactly 2, the backup folder not counted) stated? [Gap]

## Requirement Clarity

- [ ] CHK004 - Are the expected counts given as numbers (4 and 3)? [Clarity, Spec §SC-001]
- [ ] CHK005 - Is "the counts that folder reports on its own" defined by named commands? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK006 - Does FR-004 agree with the clarified edit route? [Consistency, Spec §Clarifications]
- [ ] CHK007 - Do the spec's named tests match the plan's two tests (original edited, restored edited)? [Consistency, Plan §Test plan]

## Acceptance Criteria Quality

- [ ] CHK008 - Is the planted case defined so it can fail only through the per-place comparison? [Measurability, Spec §FR-005]
- [ ] CHK009 - Are SC-001..SC-003 countable? [Measurability]

## Scenario and Edge Case Coverage

- [ ] CHK010 - Is the no-edit case covered? [Edge Case]
- [ ] CHK011 - Is the restored-copy-edited case covered? [Edge Case, Spec §Clarifications]
- [ ] CHK012 - Are older library files without per-place facts covered? [Spec §FR-006]

## Non-Functional and Scope

- [ ] CHK013 - Is offline / no provider / temporary folders stated? [Spec §FR-004]
- [ ] CHK014 - Is the scope of a product fix (if the journey finds a defect) bounded? [Spec §Assumptions]

## Notes

- Reviewed in a separate step after generation.
