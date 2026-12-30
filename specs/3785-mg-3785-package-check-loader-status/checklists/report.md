# Report Requirements Checklist: The package check names how a program really ended

**Purpose**: quality of the requirements, for the independent reader
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer found the requirement well written; it says nothing about the code. The reader ticks, not the writer.

- [ ] CHK001 Is it exact which ends count as a status, and how each is written? [Clarity, Spec §FR-001, §FR-002]
- [ ] CHK002 Are all three sentences of the research note taken over? [Completeness, Spec §FR-001, §FR-005 to §FR-007]
- [ ] CHK003 Is it defined when a DLL counts as missing, and which are never named? [Clarity, Spec §FR-003]
- [ ] CHK004 Is the unchanged part of the line stated? [Consistency, Spec §FR-002, §FR-004]
- [ ] CHK005 Are ends without a number (time limit) and files that can't be read covered? [Coverage, Spec §Clarifications, §Edge Cases]
- [ ] CHK006 Is "part of Windows" defined so that two readers name the same DLLs, and is its limit to one machine stated? [Clarity, Spec §FR-003, §Edge Cases]
- [ ] CHK007 Can each success criterion be counted from the planted cases that the stories name? [Measurability, Spec §SC-001 to §SC-003]
- [ ] CHK008 Is it stated on which systems the requirements hold? [Coverage, Spec §Edge Cases]
