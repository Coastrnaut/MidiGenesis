# Safe Removal Checklist: MG-3459

**Purpose**: Are the requirements for removing files complete, clear and safe?
**Created**: 2026-12-12 | **Feature**: [spec.md](../spec.md)

Evaluated by the feature agent on 2026-12-12 under the project rule that checklists are reviewed before implementation.

## Nothing is lost

- [x] CHK001 Is it defined when a fact counts as recorded elsewhere? [Clarity, Spec §FR-002, §FR-003, plan research D1]
- [x] CHK002 Is it defined what happens to a result that exists only in a removed note? [Completeness, Spec §FR-003]
- [x] CHK003 Is the allowed difference between the merged page and its sources limited and measurable? [Measurability, Spec §FR-004, §SC-004]
- [x] CHK004 Is equality of the packed schemas defined, field order included? [Clarity, Spec §FR-005, §SC-005]
- [x] CHK005 Is the remaining limit (wording found only in a note) stated openly? [Completeness, research D1]

## Readers

- [x] CHK006 Are all kinds of readers named that keep a page in place? [Completeness, Spec §FR-002]
- [x] CHK007 Is the order "reader first, or in the same commit" required? [Consistency, Spec §FR-009, §FR-012]
- [x] CHK008 Are the records that may go on naming an old path listed? [Clarity, Spec §SC-003, Edge Cases]
- [x] CHK009 Is it required that a page or schema that comes back is noticed? [Coverage, Spec §FR-007, §FR-008]

## Protection

- [x] CHK010 Are hold list, registration list, pin list, ledger and spec folders excluded by name? [Completeness, Spec §FR-010]
- [x] CHK011 Is it required that no existing check gets weaker? [Consistency, Spec §FR-007, §FR-008]
- [x] CHK012 Is undoing the change addressed? [Recovery, Spec §FR-012]
- [x] CHK013 Is a conflict with branches that started earlier addressed? [Edge Case, Spec Edge Cases]
- [x] CHK014 Is it said that tests are written and compiled but not run? [Assumption, Spec Assumptions]
