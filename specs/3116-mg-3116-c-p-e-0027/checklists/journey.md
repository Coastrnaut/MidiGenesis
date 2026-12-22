# Journey Requirements Checklist: MG-3116 Restore a backup, edit one copy: per-place counts

**Purpose**: Unit tests for the requirements writing of MG-3116
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion met, not that it is built.
`/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [x] CHK001 - Is the identity assumption (restore keeps the song identity) stated and backed by a source? [Assumption, Spec §Assumptions]
- [x] CHK002 - Are both text and JSON list outputs required to carry the counts? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the expected number of places (exactly 2, the backup folder not counted) stated? [Gap]

## Requirement Clarity

- [x] CHK004 - Are the expected counts given as numbers (4 and 3)? [Clarity, Spec §SC-001]
- [x] CHK005 - Is "the counts that folder reports on its own" defined by named commands? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK006 - Does FR-004 agree with the clarified edit route? [Consistency, Spec §Clarifications]
- [x] CHK007 - Do the spec's named tests match the plan's two tests (original edited, restored edited)? [Consistency, Plan §Test plan]

## Acceptance Criteria Quality

- [x] CHK008 - Is the planted case defined so it can fail only through the per-place comparison? [Measurability, Spec §FR-005]
- [x] CHK009 - Are SC-001..SC-003 countable? [Measurability]

## Scenario and Edge Case Coverage

- [x] CHK010 - Is the no-edit case covered? [Edge Case]
- [x] CHK011 - Is the restored-copy-edited case covered? [Edge Case, Spec §Clarifications]
- [x] CHK012 - Are older library files without per-place facts covered? [Spec §FR-006]

## Non-Functional and Scope

- [x] CHK013 - Is offline / no provider / temporary folders stated? [Spec §FR-004]
- [x] CHK014 - Is the scope of a product fix (if the journey finds a defect) bounded? [Spec §Assumptions]

## Notes

- Review 2026-12-22: 14/14 ticked after fixes. CHK003: FR-001 now says exactly the two song folders, the backup
  inside the original is not a place (scanRoot stops at a song folder). CHK007: the Independent Test now names both
  ac01 and ac02. CHK001: restore.h:7-9 (the verified file is copied).
