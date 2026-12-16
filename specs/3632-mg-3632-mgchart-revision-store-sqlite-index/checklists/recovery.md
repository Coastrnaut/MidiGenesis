# Recovery Requirements Quality Checklist: MG-3632

**Purpose**: Requirements quality for the revision store and index (reviewer evaluation requested in the lead brief)
**Created**: 2026-12-16
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality met, not that the work is implemented.

- [x] CHK001 Is it unambiguous which store is authoritative and which is derived? [Clarity, Spec FR-1]
- [x] CHK002 Is the treatment of quarantined, partial and unverifiable items defined for both selection and visibility? [Completeness, Spec FR-2]
- [x] CHK003 Are the checks before a pointer change listed? [Completeness, Spec FR-3]
- [x] CHK004 Is stale-writer detection defined independently of pointer bytes? [Clarity, Spec FR-4]
- [x] CHK005 Is the recovery outcome defined for every crash point, with no silent sibling choice? [Coverage, Spec FR-5, SC-1]
- [x] CHK006 Is rebuild equivalence measurable? [Measurability, Spec SC-2]
- [x] CHK007 Are the private-step limits on the trusted pointer and 9A allowance stated? [Consistency, Spec FR-6, SC-4]
- [x] CHK008 Is protection of the installed reference measurable? [Measurability, Spec FR-7, SC-5]
- [x] CHK009 Is the Qt-free boundary and the no-download rule stated for the index? [Constraint, Spec FR-8]
- [x] CHK010 Are dependencies on MG-3629, MG-3631 and MG-3618 documented? [Dependencies, Spec Assumptions]
