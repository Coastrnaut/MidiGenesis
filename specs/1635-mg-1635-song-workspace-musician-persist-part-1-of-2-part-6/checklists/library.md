# Library Requirements Checklist: Rebuilding the song library keeps a damaged list

**Purpose**: Review whether the requirements are complete, clear and consistent
**Created**: 2026-12-13
**Feature**: [spec.md](../spec.md)

**Ownership**: `[X]` means the reviewer found the requirement well written. It does not mean the work is done. Reviewed by the feature builder on 2026-12-13 before
`/speckit-analyze`, as the repository rule asks.

## Requirement Quality

- [X] CHK001 Are place and name of the kept copy defined? [Clarity, Spec §Clarifications]
- [X] CHK002 Is the order of copy and new file defined? [Clarity, Spec §FR-002]
- [X] CHK003 Is a copy that cannot be written covered? [Edge Case, Spec §FR-004]
- [X] CHK004 Is "every saved song" bounded to what the command can know? [Clarity, Spec §Clarifications]
- [X] CHK005 Is a library that is in order addressed? [Coverage, Spec §US1]
- [X] CHK006 Can "exactly the damaged bytes" be measured? [Measurability, Spec §SC-001]

## Second look (2026-12-13, this feature alone)

- [X] CHK007 Is the exit code of a successful rebuild of a damaged library stated? [Gap, Contract]
- [X] CHK008 Is the upper limit of copies stated? [Edge Case, Spec §Edge Cases]
- [X] CHK009 Is it stated who removes old copies? [Assumption, Spec §Assumptions]
