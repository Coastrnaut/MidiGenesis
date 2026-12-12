# Keyboard Checklist: compare and accept with the keyboard alone

**Purpose**: Review whether the keyboard, spoken text and confirmation requirements are complete
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written, not that the code is done.

## Completeness and clarity

- [x] CHK001 Are the four actions and the place where their keys work named exactly? [Clarity, Spec FR-001, Clarifications]
- [x] CHK002 Is it required that the shortcuts are listed and can be changed? [Completeness, Spec FR-002]
- [x] CHK003 Is a spoken name and a description required for each button? [Accessibility, Spec FR-003]
- [x] CHK004 Is the content of the question and its first answer defined? [Clarity, Spec FR-004]

## Edge cases and recovery

- [x] CHK005 Is each refusal (nothing open, unsafe, no change, newer version, read only) given an outcome? [Coverage, Spec Edge Cases]
- [x] CHK006 Is the state after No and after a refusal defined for the song, the candidate and the playback? [Recovery, Spec FR-006]
- [x] CHK007 Is the size of the change after Yes stated as a number of versions? [Measurability, Spec FR-005, SC-003]
- [x] CHK008 Is it defined where the focus is after the question closes? [Gap, Spec Edge Cases]

## Consistency

- [x] CHK009 Do the new keys have a rule against taking over keys of the studio window? [Consistency, Spec FR-008]
- [x] CHK010 Does accepting here follow the same safety rules as the decisions window? [Consistency, Spec FR-005]
- [x] CHK011 Is accepting a part clearly out of scope? [Scope, Spec Assumptions]

## Notes

- `/speckit-implement` reads these markers and does not change them.
- Review 2026-12-12 (feature agent): 10 of 11 met as written; CHK008 (focus after the question) was a gap and the spec now has an edge case for it.
