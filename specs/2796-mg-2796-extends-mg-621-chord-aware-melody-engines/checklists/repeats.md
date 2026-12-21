# Repeat Rule Checklist: A theme that does not fit the harmony loop follows the chords in its repeats

**Purpose**: Review the requirements for which notes may change
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer found the requirement well written, not that the code is done.

- [x] CHK001 Is "loops blindly" defined by a measurable test? [Clarity, Spec §Clarifications]
- [x] CHK002 Is it exact which statements and which beats may change? [Clarity, Spec §FR-001, §FR-002]
- [x] CHK003 Are all unaffected cases listed? [Completeness, Spec §FR-004]
- [x] CHK004 Is the fate of older songs defined? [Coverage, Spec §Clarifications]
- [x] CHK005 Do FR-004 and FR-005 agree that an unchanged song has no mark? [Consistency]
- [x] CHK006 Can SC-001 to SC-003 be counted? [Measurability]
- [x] CHK007 Is the order with DEVELOPMENT and KEY_CHANGE defined? [Edge Case, Spec §Edge Cases]
- [x] CHK008 Is the absence of a quality claim stated? [Assumption, Spec §Assumptions]

Reviewed 2026-12-20: all 8 items are answered by the cited sections.
