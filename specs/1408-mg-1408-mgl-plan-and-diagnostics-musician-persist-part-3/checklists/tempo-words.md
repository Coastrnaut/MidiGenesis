# Tempo Words Requirements Checklist: A tempo stated in another beat unit

**Purpose**: Review whether the requirements are complete, clear and consistent
**Created**: 2026-12-13
**Feature**: [spec.md](../spec.md)

**Ownership**: `[X]` means the reviewer found the requirement well written. It does not mean the work is done. Reviewed by the feature builder on 2026-12-13 before
`/speckit-analyze`, as the repository rule asks.

## Requirement Quality

- [X] CHK001 Are the note values and their names listed? [Completeness, Spec §Clarifications]
- [X] CHK002 Is the stored unit named? [Clarity, Spec §Clarifications]
- [X] CHK003 Are sentences that contain a note value but no beat unit addressed? [Edge Case, Spec §US1]
- [X] CHK004 Is the content of the tempo note defined? [Clarity, Spec §FR-002]
- [X] CHK005 Are ranges and out-of-range results addressed? [Coverage, Spec §Edge Cases]
- [X] CHK006 Is the protection of texts that are read today measurable? [Measurability, Spec §SC-002]

## Second look (2026-12-13, this feature alone)

- [ ] CHK007 Is the choice defined when one text states several tempos? [Gap, Spec §Edge Cases]
- [ ] CHK008 Is the difference between the two readers in that case stated? [Consistency, Spec §FR-003, §Edge Cases]
