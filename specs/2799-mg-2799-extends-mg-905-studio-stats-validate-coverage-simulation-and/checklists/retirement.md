# Retirement Checklist: stats-entry-parity

**Purpose**: requirements quality of MG-2799 | **Created**: 2026-12-21 | **Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement well written; not that code is done.

- [x] CHK001 Is "an entry uses a method" defined in an observable way? [Clarity, Spec §Clarifications]
- [x] CHK002 Is "covered" defined, including the no-alias rule? [Clarity, Spec §Clarifications]
- [x] CHK003 Are all three retirement conditions listed? [Completeness, Spec §FR-003]
- [x] CHK004 Is each defect kind tied to a planted case? [Coverage, Spec §SC-001]
- [x] CHK005 Is the guard-removed mutant named as a refused case (AC-1 test fails when reverted)? [Measurability, Spec §SC-001]
- [x] CHK006 Is the "no Python retired" outcome stated with the measured numbers? [Clarity, Spec §FR-006, §SC-003]
- [x] CHK007 Is the record format (separator, empty marker, entry naming) specified? [Completeness, Contract]
- [x] CHK008 Is the unreadable-input behaviour specified? [Edge Case, Spec §Edge Cases]
- [x] CHK009 Is read-only, offline behaviour stated? [Non-Functional, Spec §FR-005]
- [x] CHK010 Is the relation to MG-1083e (read only, unchanged) stated? [Dependency, Spec §Assumptions]
