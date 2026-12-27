# Privacy Checklist: Connected assistants get nothing of a marked song (MG-4339)

**Purpose**: Judge whether the written requirements keep marked music away from every AI
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Review Ownership**: a reader who didn't write the specification judges each box. `[x]` means the requirement is written well enough, not that anything is built.

- [x] CHK001 Are both servers and their resources covered, not only the tools? [Completeness, Spec §FR-001, §FR-002] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-001 (song server, tools and resources), FR-002 (file server)
- [x] CHK002 Is a new or unknown tool treated as one with song content? [Coverage, Spec §FR-004] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-004 (spec.md:65)
- [x] CHK003 Is it stated that the assistant can't tell the reasons apart? [Clarity, Spec §FR-003] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-003 (spec.md:64) and spec.md:18: one code and one sentence
- [x] CHK004 Is the order against other checks stated, so that no other error names content? [Consistency, Spec §FR-003] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-003 (spec.md:64) and edge spec.md:56: before every other check
- [x] CHK005 Is a mark set during a connection covered? [Coverage, US1] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): US1/AC2 (spec.md:35), SC-002 (spec.md:78)
- [x] CHK006 Is the limit of an assistant with file access written down? [Assumption] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): assumption spec.md:83
