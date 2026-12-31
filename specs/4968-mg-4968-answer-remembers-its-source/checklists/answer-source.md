# Answer-source checklist: A motif answer remembers the bars it was made from (MG-4968)

**Purpose**: Test how well the requirements are written: answers that remember their source bars
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Ownership**: the outside reader ticks a box when the requirement is written well enough. The builder leaves every box open.

- [ ] CHK001 Is it defined exactly which changes of the source bars count, and which do not? [Clarity, Spec FR-002, Clarifications]
- [ ] CHK002 Are all ways to accept an answer covered: with and without the merge option, and the window? [Completeness, Spec FR-003, FR-004, SC-001]
- [ ] CHK003 Is it stated what the refusal must name and that nothing in the song changes? [Clarity, Spec FR-003]
- [ ] CHK004 Do list, acceptance and window give the same verdict and the same reason? [Consistency, Spec FR-003, FR-004]
- [ ] CHK005 Is the way on for the person described after a refusal? [Coverage, Spec US1, US2]
- [ ] CHK006 Is the difference between acceptance (refused) and promotion (allowed and named) justified? [Consistency, Spec FR-005, Clarifications]
- [ ] CHK007 Is it specified how answers stored earlier are read, without rewriting them? [Completeness, Spec FR-006]
- [ ] CHK008 Is it stated that other proposals behave as before? [Scope, Spec FR-007, Assumptions]
- [ ] CHK009 Are a deleted part, a change that was taken back, several bars and a change of harmony only covered? [Edge Case, Spec Edge Cases]
- [ ] CHK010 Can the success criteria be counted, with a planted fault? [Measurability, Spec SC-001, SC-002, SC-003]
