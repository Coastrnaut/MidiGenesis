# Edit Impact Checklist: MG-3314

**Purpose**: Unit tests for the requirements of the edit impact review
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean the code is done.

## Counting Rules

- [x] CHK001 Is every counted note field named, and is one note changed in two fields counted once as changed and once per field? [Clarity, Spec §FR-001]
- [x] CHK002 Is the controller matching key (track, tick, type, number) stated, with what counts as changed versus removed and added? [Clarity, Spec §Clarifications, FR-002]
- [x] CHK003 Are notes matched by stable id, with a track only on one side covered? [Completeness, Spec §Edge Cases]

## Target and Locks

- [x] CHK004 Is "inside the target" defined for notes (both sides) and for controllers? [Clarity, Spec §FR-003]
- [x] CHK005 Are all lock kinds (track, note, notes region lock) named for lock changes, and is the side whose locks count stated? [Completeness, Spec §FR-004]
- [x] CHK006 Is the empty-target case defined? [Edge Case, Spec §Edge Cases]

## Doubling

- [x] CHK007 Is a doubling defined by measurable terms (onset tick, pitch distance multiple of 12), and is "new" defined against the before version? [Measurability, Spec §FR-005]
- [x] CHK008 Are drum tracks excluded with a reason? [Assumption, Spec §Edge Cases, Research]

## Reject Keeps the Selection

- [x] CHK009 Are the parts of the selection that must stay the same listed (tracks, active track, notes, range)? [Completeness, Spec §US4, SC-003]
- [x] CHK010 Is the keyboard route of Reject stated without adding a new shortcut? [Coverage, Plan §Constitution Check]

## Acceptance and Scope

- [x] CHK011 Are the planted faults that the oracle must refuse named? [Measurability, Spec §SC-002]
- [x] CHK012 Is AC-1's existing proof named by its test? [Traceability, Spec §US5, SC-004]

## Notes

- Review 2026-12-21: 12 of 12 met. CHK001 and CHK005 failed first; FR-001 now states the double counting and
  FR-004 the lock side and the region lock test.

- `/speckit-implement` reads checklist state but does not change markers.
