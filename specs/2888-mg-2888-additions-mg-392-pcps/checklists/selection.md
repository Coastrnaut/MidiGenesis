# Selection checklist: A set range of bars keeps the chosen notes (MG-2888)

**Purpose**: Test how well the requirements are written: selected notes after an edit, an undo and a redo
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Ownership**: the outside reader ticks a box when the requirement is written well enough. The builder leaves every box open.

- [ ] CHK001 Is it specified when a range selects notes and when it does not? [Clarity, Spec FR-001, FR-002]
- [ ] CHK002 Are edit, undo, redo and Delete each covered? [Coverage, Spec US1]
- [ ] CHK003 Is choosing the same range again specified? [Edge Case, Spec FR-003]
- [ ] CHK004 Is the selection that the range itself made covered after an edit? [Completeness, Spec FR-004]
- [ ] CHK005 Are all ways to choose a range named? [Completeness, Spec FR-002]
- [ ] CHK006 Is a change of branch specified? [Coverage, Spec FR-005, US3]
- [ ] CHK007 Are a range that no longer exists and another song covered? [Edge Case, Spec Edge Cases]
- [ ] CHK008 Is it stated which parts of the ledger's acceptance are built already, and by which tests? [Traceability, Spec Assumptions]
- [ ] CHK009 Are the success criteria counted in notes, with a planted fault? [Measurability, Spec SC-001, SC-002, SC-004]
