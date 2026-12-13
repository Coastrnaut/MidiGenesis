# Round Trip Requirements Checklist: Export, import and export again gives the same file

**Purpose**: Review whether the requirements are complete, clear and consistent
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[X]` means the reviewer found the requirement well written. It does not mean the work is done. Reviewed by the feature builder on 2026-12-12 before
`/speckit-analyze`, as the repository rule asks.

## Requirement Quality

- [X] CHK001 Is the compared export named? [Clarity, Spec §Clarifications]
- [X] CHK002 Is the case of a track without events defined? [Coverage, Spec §FR-002]
- [X] CHK003 Can "the same" be measured? [Measurability, Spec §SC-001]

## Second pass against the program (2026-12-13)

- [X] CHK004 Does the spec say which title a song without one gets after an import, and what that does to the second file? [Gap, Spec §Edge Cases]
- [X] CHK005 Is it named which songs SC-001 is measured with? [Measurability, Spec §SC-001]
- [X] CHK006 Does the spec say whether the rule also holds with the opt-in song marks? [Coverage, Spec §Assumptions]

## Notes

- Questions that were open while reading are answered in the clarifications.
- Second pass, 2026-12-13: every mark was removed and set again after reading spec, code and tests. CHK004 to CHK006 were not met and are now answered in the spec; the case
  without a title was found by exporting five generated songs twice.
