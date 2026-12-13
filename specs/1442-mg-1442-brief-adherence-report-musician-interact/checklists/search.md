# Search Requirements Checklist: Find a genre profile by text and metre

**Purpose**: Review whether the requirements are complete, clear and consistent
**Created**: 2026-12-13
**Feature**: [spec.md](../spec.md)

**Ownership**: `[X]` means the reviewer found the requirement well written. It does not mean the work is done. Reviewed by the feature builder on 2026-12-13 before
`/speckit-analyze`, as the repository rule asks.

## Requirement Quality

- [X] CHK001 Are the spellings that must find the same profile listed? [Clarity, Spec §US1]
- [X] CHK002 Is it defined which words of a profile are searched? [Completeness, Spec §FR-001]
- [X] CHK003 Is the result for no match defined? [Edge Case, Spec §Clarifications]
- [X] CHK004 Is the comparison of metres defined for metres of equal length (6/8 and 3/4)? [Clarity, Spec §Edge Cases]
- [X] CHK005 Is the output without options fixed? [Consistency, Spec §FR-004]
- [X] CHK006 Are the refused inputs and their exit code named? [Coverage, Spec §FR-005]

## Second look (2026-12-13, this feature alone)

- [ ] CHK007 Is it stated whether a short text may match across two words? [Edge Case, Spec §Edge Cases]
- [ ] CHK008 Is the meaning of "contains" the same for id, name and prompt word? [Consistency, Spec §FR-001]
