# Report Requirements Checklist: The package check names how a program really ended

**Purpose**: quality of the requirements, for the independent reader
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer found the requirement well written; it says nothing about the code. The reader ticks, not the writer.

**"g34d" beside a tick**: independent reader, yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 1 (kept as reads-g34d-block1.md, sha256 e95547ca30), read at cd0451833d, which takes over C:/GIT/MidiGenesis-tmp/closeout/reads-g18-audit-faults-3b.md (sha256 c3fac1406b, read at 8f73836cc6; this folder is the same at both). Ticked by hand from those reports on 2026-12-30.

- [x] CHK001 (g34d) Is it exact which ends count as a status, and how each is written? [Clarity, Spec §FR-001, §FR-002]
- [x] CHK002 (g34d) Are all three sentences of the research note taken over? [Completeness, Spec §FR-001, §FR-005 to §FR-007]
- [x] CHK003 (g34d) Is it defined when a DLL counts as missing, and which are never named? [Clarity, Spec §FR-003]
- [x] CHK004 (g34d) Is the unchanged part of the line stated? [Consistency, Spec §FR-002, §FR-004]
- [x] CHK005 (g34d) Are ends without a number (time limit) and files that can't be read covered? [Coverage, Spec §Clarifications, §Edge Cases]
- [x] CHK006 (g34d) Is "part of Windows" defined so that two readers name the same DLLs, and is its limit to one machine stated? [Clarity, Spec §FR-003, §Edge Cases]
- [x] CHK007 (g34d) Can each success criterion be counted from the planted cases that the stories name? [Measurability, Spec §SC-001 to §SC-003]
- [x] CHK008 (g34d) Is it stated on which systems the requirements hold? [Coverage, Spec §Edge Cases]
