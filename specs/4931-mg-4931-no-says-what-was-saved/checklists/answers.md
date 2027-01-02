# Answers checklist: No says what was saved (MG-4931)

**Purpose**: Test how well the requirements are written: the question, the answer No, the refusals, the quiet case
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Ownership**: the outside reader ticks a box when the requirement is written well enough. The builder leaves every box open.

- [ ] CHK001 Is the reason for saving before the question documented with its alternative? [Completeness, Clarifications, Research]
- [ ] CHK002 Is it specified what the question says, and when? [Clarity, Spec FR-001]
- [ ] CHK003 Is it specified what the song contains after No? [Completeness, Spec FR-002, SC-002]
- [ ] CHK004 Are refusals after a save covered? [Coverage, Spec FR-003, Edge Cases]
- [ ] CHK005 Is the case without waiting edits defined precisely enough to test? [Clarity, Spec FR-004]
- [ ] CHK006 Are all questions that promote or accept accounted for? [Coverage, Edge Cases, Research]
