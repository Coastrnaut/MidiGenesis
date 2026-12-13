# Piano Roll Requirements Checklist: Only the drum rows in use

**Purpose**: Review whether the requirements are complete, clear and consistent
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[X]` means the reviewer found the requirement well written. It does not mean the work is done. Reviewed by the feature builder on 2026-12-12 before
`/speckit-analyze`, as the repository rule asks.

## Requirement Quality

- [X] CHK001 Is the state before the first use defined (on or off)? [Clarity, Spec §Clarifications]
- [X] CHK002 Is it said that present keys keep their meaning? [Consistency, Spec §Clarifications]
- [X] CHK003 Is the case "The drum track is empty and no row was added" covered? [Coverage, Spec §Edge Cases]
- [X] CHK004 Can the first success criterion be counted? [Measurability, Spec §SC-001]
- [X] CHK005 Is it stated what must not change in the song? [Completeness, Spec §Requirements]

## Second pass against the program (2026-12-13)

- [X] CHK006 Is "used" defined for hidden tracks and for tracks that are no drum tracks? [Clarity, Spec §Clarifications]
- [X] CHK007 Is it defined which parts of the view return when folding ends? [Clarity, Spec §FR-004]
- [X] CHK008 Is closing the window while the view is folded covered? [Gap, Spec §Edge Cases]
- [X] CHK009 Is it defined how long an added row stays? [Completeness, Spec §FR-003]

## Notes

- Questions that were open while reading are answered in the clarifications.
- Second pass, 2026-12-13: every mark was removed and set again after reading spec, code and tests. CHK006 to CHK009 were not met; the spec now answers them.
