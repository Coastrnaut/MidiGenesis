# Round Trip Requirements Checklist: A safe export: muted tracks, notation, changed target

**Purpose**: Review whether the requirements are complete, clear and consistent
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[X]` means the reviewer found the requirement well written. It does not mean the work is done. Reviewed by the feature builder on 2026-12-12 before
`/speckit-analyze`, as the repository rule asks.

## Requirement Quality

- [X] CHK001 Is it said which files leave muted tracks out? [Completeness, Spec §Clarifications]
- [X] CHK002 Is "bad spelling" defined? [Clarity, Spec §Clarifications]
- [X] CHK003 Is "changed target" defined? [Clarity, Spec §Clarifications]
- [X] CHK004 Is the case of all tracks muted covered? [Coverage, Spec §FR-003]

## Second pass against the program (2026-12-13)

- [X] CHK005 Is every place named where the notation findings are shown? [Completeness, Spec §FR-004]
- [X] CHK006 Is it defined what the check says when it cannot read the score? [Gap, Spec §FR-004]
- [X] CHK007 Does "before anything is written" also cover the destination folder? [Clarity, Spec §FR-003]
- [X] CHK008 Is it defined where a left-out track is named, per command? [Completeness, Spec §FR-002]
- [X] CHK009 Is it defined how many findings are shown and where all of them are? [Gap, Spec §Edge Cases]

## Notes

- Questions that were open while reading are answered in the clarifications.
- Second pass, 2026-12-13: every mark was removed and set again after reading spec, code and tests. CHK005 to CHK009 were not met; the spec now answers them.
