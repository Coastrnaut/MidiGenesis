# Round Trip Requirements Checklist: Open a MusicXML score as a song

**Purpose**: Review whether the requirements are complete, clear and consistent
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[X]` means the reviewer found the requirement well written. It does not mean the work is done. Reviewed by the feature builder on 2026-12-12 before
`/speckit-analyze`, as the repository rule asks.

## Requirement Quality

- [X] CHK001 Are the read kinds of notation listed? [Completeness, Spec §FR-001]
- [X] CHK002 Is F1 defined by pitch, start and length? [Clarity, Spec §US1]
- [X] CHK003 Are hostile files covered? [Coverage, Spec §FR-004]
- [X] CHK004 Are upbeats and repeats covered? [Coverage, Spec §Clarifications]

## Second pass against the program (2026-12-13)

- [X] CHK005 Is every command that must read a score named? [Completeness, Spec §FR-005]
- [X] CHK006 Is it defined what is said about a legal score in another encoding? [Clarity, Spec §FR-004]
- [X] CHK007 Is it stated where the parts of a transposing instrument and triplets end up in the song? [Coverage, Spec §Edge Cases]
- [X] CHK008 Is it said which programs do not read scores? [Completeness, Spec §FR-005]

## Notes

- Questions that were open while reading are answered in the clarifications.
- Second pass, 2026-12-13: every mark was removed and set again after reading spec, code and tests. CHK005 to CHK008 were not met or only in part; the spec and the contract now answer them.
