# Round Trip Requirements Checklist: What a song keeps through export and import

**Purpose**: Review whether the requirements are complete, clear and consistent
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[X]` means the reviewer found the requirement well written. It does not mean the work is done. Reviewed by the feature builder on 2026-12-12 before
`/speckit-analyze`, as the repository rule asks.

## Requirement Quality

- [X] CHK001 Is the place of the roles in the file defined? [Completeness, Spec §Clarifications]
- [X] CHK002 Is the default of every new option stated? [Clarity, Spec §FR-007]
- [X] CHK003 Are two contradicting marks covered? [Coverage, Spec §Edge Cases]
- [X] CHK004 Can "equal lists" be measured? [Measurability, Spec §SC-003]

## Second pass against the program (2026-12-13)

- [X] CHK005 Is it defined which export the order of bank selects is asked for? [Clarity, Spec §FR-002]
- [X] CHK006 Are songs with more parts than MIDI channels covered? [Coverage, Spec §Edge Cases]
- [X] CHK007 Is it defined what happens to the roles of parts that share a channel in a format 0 file? [Gap, Spec §SC-001]
- [X] CHK008 Is it defined when an imported AI mark is written again? [Consistency, Spec §FR-004]
- [X] CHK009 Is it defined what the version in a report means for a song that is no project? [Gap, Spec §FR-005]

## Notes

- Questions that were open while reading are answered in the clarifications.
- Second pass, 2026-12-13: every mark was removed and set again after reading spec, code and tests. CHK005 to CHK009 were not met; the spec and the contract now answer them.
