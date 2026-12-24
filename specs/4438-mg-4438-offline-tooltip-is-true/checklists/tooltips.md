# Tooltips Checklist: The tooltip of Offline says what is true (MG-4438)

**Purpose**: is it specified so that both tooltips and the page about what is sent are true, and so that nothing else changes?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write
the specification judges them.

## Requirement Completeness

- [x] CHK001 Are both new texts given word for word? [Completeness, Spec §FR-001] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): table spec.md:31-32, word for word as in src/gui/panels.cpp:566-575
- [x] CHK002 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §Assumptions] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): spec.md:110-111; docs/guides/ai-composer.md:31-32,1432 and privacy-security.md:278-279 say it
- [x] CHK003 Is it stated why **Local only** changes too, although only **Offline** was named? [Completeness, Spec §Clarifications] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): spec.md:40 and :106

- [x] CHK009 Are all sentences of the page without a provider given word for word, and is it said what stays with a provider? [Completeness, Spec §FR-006] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): spec.md:22-25 and FR-006 (with a provider the text stays)

## Requirement Clarity

- [x] CHK004 Can a person without technical knowledge follow both texts? [Clarity, Spec §Input] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): both texts are plain sentences; the one command is given with what to add (spec.md:31)
- [x] CHK005 Is it clear that batches started in the studio are not meant? [Clarity, Spec §Edge Cases] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): edge spec.md:79

## Requirement Consistency

- [x] CHK006 Do the tooltips say the same as the guides? [Consistency, Spec §FR-004] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-004 (spec.md:90); the guides name the same exception and the same stop command
- [x] CHK007 Is it explained why other texts with "nothing leaves this computer" stay? [Consistency, Spec §Assumptions, §Clarifications] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): assumption spec.md:107-108

## Acceptance Criteria Quality

- [x] CHK008 Can "only texts change" be measured? [Measurability, Spec §SC-003] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): SC-003 (spec.md:102) is a count (whether it is true: see requirements #15)
