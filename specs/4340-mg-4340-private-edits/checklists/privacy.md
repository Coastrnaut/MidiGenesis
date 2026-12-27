# Privacy Checklist: Marked music stays marked (MG-4340)

**Purpose**: Judge whether the written requirements keep marked music away from every AI
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Review Ownership**: a reader who didn't write the specification judges each box. `[x]` means the requirement is written well enough, not that anything is built.

- [x] CHK001 Is "copy of marked music" defined so that two readers decide alike? [Clarity, Clarifications] -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): the definition (same steps and rhythm of at least 3 notes) did not cover an offline variation, which US1/AC3 and MG-4303 FR-014 mark; it now names every result of an offline variation (lead 2026-12-23); open for a second look -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 164): repaired with its sentence; open until a reader has seen the repair (reader tick00, 2026-12-24: right)
- [x] CHK002 Is the known limit of that definition written down? [Edge Case] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): edge case spec.md:68
- [x] CHK003 Are copies into another song and new songs covered? [Coverage, Spec §FR-003] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-003 (spec.md:76) and US1/AC4 (spec.md:37)
- [x] CHK004 Are exports of older versions, drafts and candidates covered? [Coverage, Spec §FR-005] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-005 (spec.md:78) and US2/AC3
- [x] CHK005 Is it stated what an import does without an answer? [Exception, Spec §FR-006] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-006 (spec.md:79) 'MUST stop'
- [x] CHK006 Is it stated who may change a marked part and who may not? [Clarity, Spec §FR-007] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-007 (spec.md:80), US3, edge spec.md:66-67
