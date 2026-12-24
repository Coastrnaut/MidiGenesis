# Preview Checklist: The preview's tempo is the tempo in the written file (MG-4284)

**Purpose**: is it written clearly which tempo the preview shows, how it explains it, and what stays as it is?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write
the specification judges them.

## Requirement Completeness

- [x] CHK001 Are all four kinds of tempo words covered by a scenario? [Completeness, Spec §Story 1] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK002 Is every caller of the tempo-word reading listed with a verdict? [Completeness, Spec §FR-006, research.md §R1] -> wrong on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md); the text is repaired by its builder (a7d59 on fix/small-waiting or a612), then a second look -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): brief_readback_check.cpp:132 calls applyTempoWords and had no row in research.md R1; row added; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): I searched src, include, tests and tools for the call: main.cpp three times, lab_commands.cpp:138, brief_readback.cpp, brief_readback_check.cpp:132, brief_tempo_words_mg1405_check.cpp; each has a row with a verdict in research.md R1.
- [x] CHK003 Which public page names this behaviour, and does it change with this feature? [Gap] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)

## Requirement Clarity

- [x] CHK004 Is the exact wording given for a word with a range and for a moderate word? [Clarity, contracts/tempo-line.md] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK005 Is it clear which side is right when preview and song differ? [Clarity, Spec §Clarifications, §Assumptions] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)

## Requirement Consistency

- [x] CHK006 Do the ranges agree in the story, the scenarios and the contract? [Consistency] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK007 Is the older contract of MG-3329 named where the wording departs from it? [Consistency, Spec §Assumptions] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)

## Acceptance Criteria Quality

- [x] CHK008 Is the written tempo measured from the file and not from another message of the program? [Measurability, Spec §Story 1] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK009 Does each requirement have a scenario or a criterion? [Measurability, Spec §FR-001..007] -> wrong on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md); the text is repaired by its builder (a7d59 on fix/small-waiting or a612), then a second look -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-001 US1 and SC-001, FR-002 US2/1 and SC-002, FR-003 US2/2, FR-004 US2/3, FR-005 SC-004, FR-006 and FR-007 SC-005 (spec.md:97-102).

## Edge Cases and Scope

- [x] CHK010 Are a tempo in numbers, an edited tempo and two words covered? [Coverage, Spec §Edge Cases] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK011 Is it stated that repeated stored songs keep their bytes? [Coverage, Spec §FR-005] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK012 Is the ignored length in words named and left out openly? [Assumption, Spec §Assumptions] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
