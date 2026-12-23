# Privacy Checklist: Connected assistants get nothing of a marked song (MG-4339)

**Purpose**: Judge whether the written requirements keep marked music away from every AI
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Review Ownership**: a reader who didn't write the specification judges each box. `[x]` means the requirement is written well enough, not that anything is built.

- [ ] CHK001 Are both servers and their resources covered, not only the tools? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 Is a new or unknown tool treated as one with song content? [Coverage, Spec §FR-004]
- [ ] CHK003 Is it stated that the assistant can't tell the reasons apart? [Clarity, Spec §FR-003]
- [ ] CHK004 Is the order against other checks stated, so that no other error names content? [Consistency, Spec §FR-003]
- [ ] CHK005 Is a mark set during a connection covered? [Coverage, US1]
- [ ] CHK006 Is the limit of an assistant with file access written down? [Assumption]
