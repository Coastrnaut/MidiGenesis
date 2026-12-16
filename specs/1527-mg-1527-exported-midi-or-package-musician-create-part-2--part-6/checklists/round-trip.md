# Round Trip Requirements Checklist: Chord symbols come back from a MIDI file

**Purpose**: Review whether the requirements are complete, clear and consistent
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[X]` means the reviewer found the requirement well written. It does not mean the work is done. Reviewed by the feature builder on 2026-12-12 before
`/speckit-analyze`, as the repository rule asks.

## Requirement Quality

- [X] CHK001 Are all parts of a chord listed? [Completeness, Spec §FR-001]
- [X] CHK002 Is the default stated? [Clarity, Spec §Clarifications]
- [X] CHK003 Is a damaged mark covered? [Coverage, Spec §FR-003]
- [X] CHK004 Does FR-004 agree with the rule that exports keep their bytes? [Consistency]

## Second pass against the program (2026-12-13)

- [X] CHK005 Is it defined where a damaged mark is reported, and where not? [Clarity, Spec §FR-003]
- [X] CHK006 Is it defined what happens to a chord that the mark cannot hold? [Gap, Spec §Edge Cases]
- [X] CHK007 Is it named which song SC-001 is measured with? [Measurability, Spec §SC-001]
- [X] CHK008 Are all commands named that offer the option? [Completeness, Spec §FR-001]

## Notes

- Questions that were open while reading are answered in the clarifications.
- Second pass, 2026-12-13: every mark was removed and set again after reading spec, code and tests. CHK005 to CHK008 were not met; the spec now answers them.
