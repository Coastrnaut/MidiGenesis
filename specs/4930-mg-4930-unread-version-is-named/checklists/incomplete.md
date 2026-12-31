# Incomplete comparison checklist: An older version that cannot be read is named (MG-4930)

**Purpose**: Test how well the requirements are written: when it is said, what is named, when it stays silent
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Ownership**: the outside reader ticks a box when the requirement is written well enough. The builder leaves every box open.

- [ ] CHK001 Is it specified what happens after a version that cannot be read? [Completeness, Spec FR-001]
- [ ] CHK002 Is it specified what the person is told, with the numbers? [Completeness, Spec FR-002]
- [ ] CHK003 Is the case defined in which the version before it is unknown? [Coverage, Spec FR-003]
- [ ] CHK004 Is the condition for silence precise enough to test? [Clarity, Spec FR-005, Clarifications]
- [ ] CHK005 Is the difference between damage and the limit of 50 versions stated? [Clarity, Edge Cases]
- [ ] CHK006 Are the routes defined without contradiction to MG-4737 and MG-4929? [Consistency, Spec FR-006]
- [ ] CHK007 Can each success criterion be measured? [Measurability, Spec SC-001 to SC-003]
