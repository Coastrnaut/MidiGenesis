# Piano Roll Requirements Checklist: Time range, swing inside it, and better new notes

**Purpose**: Review whether the requirements are complete, clear and consistent
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[X]` means the reviewer found the requirement well written. It does not mean the work is done. Reviewed by the feature builder on 2026-12-12 before
`/speckit-analyze`, as the repository rule asks.

## Requirement Quality

- [X] CHK001 Is the state before the first use defined (on or off)? [Clarity, Spec §Clarifications]
- [X] CHK002 Is it said that present keys keep their meaning? [Consistency, Spec §Clarifications]
- [X] CHK003 Is the case "The range would end before it begins" covered? [Coverage, Spec §Edge Cases]
- [X] CHK004 Can the first success criterion be counted? [Measurability, Spec §SC-001]
- [X] CHK005 Is it stated what must not change in the song? [Completeness, Spec §Requirements]

## Second pass against the program (2026-12-13)

- [X] CHK006 Is the size of a step defined when the grid is off? [Gap, Spec §Clarifications]
- [X] CHK007 Is it defined when the time range ends, also for another song? [Gap, Spec §Clarifications]
- [X] CHK008 Is "last edited" defined the same way in the clarification and in FR-005? [Consistency, Spec §FR-005]
- [X] CHK009 Is the case without a selection and without a range covered? [Gap, Spec §Edge Cases]

## Notes

- Questions that were open while reading are answered in the clarifications.
- Second pass, 2026-12-13: every mark was removed and set again after reading spec, code and tests. CHK006 to CHK009 were not met; the spec now answers them.
