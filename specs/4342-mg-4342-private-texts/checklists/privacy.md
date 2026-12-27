# Privacy Checklist: Public texts say what is true about private parts (MG-4342)

**Purpose**: Judge whether the written requirements keep marked music away from every AI
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Review Ownership**: a reader who didn't write the specification judges each box. `[x]` means the requirement is written well enough, not that anything is built.

- [x] CHK001 Is every page that mentions private parts in the list, or found by the check? [Completeness, Spec §FR-001, §FR-004] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-004 (spec.md:47) and the edge case spec.md:38
- [x] CHK002 Are the limits complete: file not encrypted, exports, MIDI files, earlier sends, assistants with file access? [Completeness, US1] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): US1/AC2 (spec.md:33)
- [x] CHK003 Is it stated that stage 2 isn't announced? [Clarity, Spec §FR-001] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-001 (spec.md:44), spec.md:17
- [x] CHK004 Do program texts and pages have to say the same? [Consistency, Spec §FR-002] -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-002 did not reserve the words; it now does ("private part" only for marks). The AI panel TT cites already says "e-mail addresses, file paths or keys" (ai_answer_box.cpp:39 and MG-4260 spec.md:235 at this tip), so no MG-4260 change is needed. FR-002 also gets the consent sentence for the Claude API and model servers (lead 2026-12-23; built by a263); Claude Code's text is the owner's: open; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-002 (:45) binds the program texts to the pages and keeps "private part" for marks. The sentence stands in both texts of the gate 2 copy (src/ai/api_verb_route.cpp:111, src/qt/consent.cpp:41); Claude Code's text is named as the exception. The clash with MG-4437 is settled by its FR-009 (a higher number: consent_store.h:43-47).
