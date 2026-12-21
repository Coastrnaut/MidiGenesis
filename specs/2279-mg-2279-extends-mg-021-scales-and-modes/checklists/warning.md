# Warning Rules Checklist: The transform report names transposed notes that leave the key

**Purpose**: Review the requirements for when and how the report warns
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer found the requirement well written, not that the code is done.

- [x] CHK001 Are the reports that warn named? [Completeness, Spec §Clarifications]
- [x] CHK002 Is the target mode defined when the key changes? [Clarity, Spec §Clarifications]
- [x] CHK003 Is it defined whether a note that was already outside the key counts? [Clarity, Spec §FR-001]
- [x] CHK004 Do FR-002 and FR-003 agree that the edit is written although it warns? [Consistency]
- [x] CHK005 Can "0 missed, 0 false" be measured on planted cases? [Measurability, Spec §SC-001]
- [x] CHK006 Are drums and songs without a key covered? [Edge Case, Spec §FR-005]
- [x] CHK007 Is the number of named pitches bounded? [Edge Case, Spec §Edge Cases]

Reviewed 2026-12-20: all 7 items are answered by the cited sections.
