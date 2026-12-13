# Recovery Requirements Checklist: Back up, archive and restore a song from the command line

**Purpose**: Review whether the requirements are complete, clear and consistent
**Created**: 2026-12-13
**Feature**: [spec.md](../spec.md)

**Ownership**: `[X]` means the reviewer found the requirement well written. It does not mean the work is done. Reviewed by the feature builder on 2026-12-13 before
`/speckit-analyze`, as the repository rule asks.

## Requirement Quality

- [X] CHK001 Is "without touching the original" defined for each command? [Clarity, Spec §FR-005, §SC-002]
- [X] CHK002 Are targets that exist covered, the original's folder included? [Coverage, Spec §US1]
- [X] CHK003 Are damaged sources covered? [Edge Case, Spec §FR-006]
- [X] CHK004 Is the state after a failed restore defined? [Completeness, Spec §FR-004]
- [X] CHK005 Is the handling of private AI texts defined? [Privacy, Spec §FR-009]
- [X] CHK006 Is a song that is open elsewhere addressed? [Coverage, Spec §Clarifications]
- [X] CHK007 Can "the same versions" be measured? [Measurability, Spec §SC-001]

## Second look (2026-12-13, this feature alone)

- [ ] CHK008 Is the identity of a restored song defined? [Gap, Spec §Clarifications]
- [ ] CHK009 Is a target inside the source addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK010 Is the effect of making a backup on the original folder limited? [Clarity, Spec §Assumptions]
