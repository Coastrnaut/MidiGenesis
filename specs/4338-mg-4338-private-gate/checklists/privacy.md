# Privacy Checklist: No AI request with a marked song (MG-4338)

**Purpose**: Judge whether the written requirements keep marked music away from every AI
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Review Ownership**: a reader who didn't write the specification judges each box. `[x]` means the requirement is written well enough, not that anything is built.

- [ ] CHK001 Is every route R1 to R11 of the shared list named, with the expected end state in stage 1? [Completeness, Spec §FR-004] -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-004 named R1, R2, R6-R9 only and the spec said R3-R5 "go out as before", while MG-4303 spec.md:235 and privacy-security.md:187-190 refuse them from inside a marked song; now refused in stage 1 (lead 2026-12-23) in the clarification, US1 scenarios 3-4 and FR-004; R10/R11 go on; open for a second look -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 133): repaired with its sentence; open until a reader has seen the repair
- [x] CHK002 Is it stated what happens to a request that says nothing about its content, with no exception? [Clarity, Spec §FR-003] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-003 (spec.md:76) and spec.md:18: refused, no exception
- [x] CHK003 Is it clear whose marks count when another song is open at the send? [Clarity, Spec §FR-001, US2] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-001 (spec.md:74), US2/AC4, spec.md:17
- [x] CHK004 Are requirements given for saved, waiting, repeated and retried requests? [Coverage, Spec §FR-006] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-006 (spec.md:79) and US2
- [x] CHK005 Is the order of private check, consent, cost and network stated without doubt? [Consistency, Spec §FR-004] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-004 (spec.md:77) and contracts/send-gate.md:5,14
- [x] CHK006 Is "nothing was sent" defined so that it can be measured? [Measurability, Spec §FR-005] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-005 (spec.md:78), SC-001 (spec.md:92): 0 requests counted
- [x] CHK007 Is it stated that models on this computer count as an AI? [Clarity, Clarifications] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): spec.md:20
- [x] CHK008 Is the case of a song that was closed or can't be found covered? [Edge Case] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): edge case spec.md:65
- [x] CHK009 Is the limit of a request that has already started written down? [Assumption] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): assumption spec.md:101
