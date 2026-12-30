# Answers Requirements Checklist: Plan edits over MCP say what a lock left out and how to go on

**Purpose**: quality of the requirements, for the independent reader
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer found the requirement well written; it says nothing about the code. The reader ticks, not the writer.

- [ ] CHK001 Are the tools named, and is it said why two others aren't among them? [Completeness, Spec §Clarifications]
- [ ] CHK002 Is it clear what counts as left out, also when the note that stays isn't locked? [Clarity, Spec §FR-001, §Edge Cases]
- [ ] CHK003 Are the limit of the list and the full number stated? [Clarity, Spec §FR-002]
- [ ] CHK004 Is the way of `generator.apply` without a list named? [Gap, Spec §Clarifications]
- [ ] CHK005 Is it stated which refusals get the sentence about unlocking and which don't? [Consistency, Spec §FR-004, §FR-005, §User Story 2]
- [ ] CHK006 Is it stated that the locks stay as strong as before? [Security, Spec §FR-006]
- [ ] CHK007 Is it stated which edit a list belongs to when a candidate comes from another one, or when an edit has several steps? [Clarity, Spec §Clarifications]
- [ ] CHK008 Are new notes that clash with each other covered, and does the reason fit them? [Edge Case, Spec §Edge Cases]
- [ ] CHK009 Can each success criterion be counted from the answers alone? [Measurability, Spec §SC-001 to §SC-003]
