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

## Appended 2026-12-21 (second speckit-checklist run, after the regenerated plan)

### Retirement guard

- [x] CHK011 Is "every method covered" defined once and used the same way in spec FR-003/FR-004 and the data model? [Consistency, Spec §FR-003, Data Model §Retirement state]
- [x] CHK012 Is it specified that the guard passes while stats.py is kept and gaps are open, so the real tree stays green? [Clarity, Spec §US1 AS-2, Research]

### Per-entry record

- [x] CHK013 Is the entry identifier derived from the file name stated exactly (prefix, digits, which files count)? [Clarity, Data Model §Entry parity row]
- [x] CHK014 Are sorting and separator rules for the methods and uncovered columns stated? [Completeness, Data Model]
- [x] CHK015 Is a malformed row (fewer than three cells) given a defect kind? [Edge Case, Data Model]

### Coverage definition

- [x] CHK016 Is the limit of the static trace (an id built at run time is not seen) recorded as an assumption? [Assumption, Research]

### Defects and output

- [x] CHK017 Are the output line formats and exit codes for OK, FAIL and unreadable input specified? [Measurability, Contract]

### Read-only

- [x] CHK018 Is the rule that MG-1083e's check and record are only read, never changed, stated consistently in spec and plan? [Consistency, Spec §Assumptions, Plan §Structure Decision]
