# Song Request Requirements Checklist: A length in time, a flag for every brief field, and notes that count in the metre

**Purpose**: Review whether the requirements are complete, clear and consistent
**Created**: 2026-12-13
**Feature**: [spec.md](../spec.md)

**Ownership**: `[X]` means the reviewer found the requirement well written. It does not mean the work is done. Reviewed by the feature builder on 2026-12-13 before
`/speckit-analyze`, as the repository rule asks.

## Requirement Quality

- [X] CHK001 Are the fields that need a flag listed, with the flag of each? [Completeness, Spec §FR-006]
- [X] CHK002 Is the accuracy of the length measurable? [Measurability, Spec §SC-001]
- [X] CHK003 Is "grouped in the metre" defined by countable positions? [Clarity, Spec §Clarifications, §SC-002]
- [X] CHK004 Is it stated which engines are not covered? [Coverage, Spec §Assumptions]
- [X] CHK005 Is it stated which songs keep their notes? [Consistency, Spec §FR-004]
- [X] CHK006 Is it stated what happens to fields that the offline engines cannot use? [Clarity, Spec §FR-008]
- [X] CHK007 Are conflicting and out-of-range values covered? [Edge Case, Spec §Edge Cases]
- [X] CHK008 Is reproduction of a stored song covered? [Coverage, Spec §FR-005, §US1]

## Second look (2026-12-13, this feature alone)

- [ ] CHK009 Is the match of instrument words defined exactly? [Clarity, Spec §Edge Cases]
- [ ] CHK010 Is the combination of `--instruments` and `--strategy` defined? [Gap, Spec §Edge Cases]
- [ ] CHK011 Is the behaviour defined for profiles that a brief does not know? [Coverage, Spec §Edge Cases]
- [ ] CHK012 Does FR-006 name the place where a missing flag is caught? [Consistency, Spec §FR-006]
