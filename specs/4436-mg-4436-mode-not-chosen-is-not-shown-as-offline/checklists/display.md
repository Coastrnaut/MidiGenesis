# Display Checklist: A network mode that was not chosen is not shown as Offline (MG-4436)

**Purpose**: is it specified so that the studio never names a mode that nobody chose, and so that nothing else changes?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write
the specification judges them.

## Requirement Completeness

- [x] CHK001 Is every place named that says the network mode before a choice, with its old and its new text? [Completeness, Spec §The gap today, §FR-004] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): table spec.md:19-27; code places src/gui/panels.cpp:576,899,983,995,1291, ai_connection.cpp:234
- [x] CHK002 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-008, §Assumptions] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-008 (spec.md:102), spec.md:124; the pages say it: docs/guides/privacy-security.md:275, ai-composer.md:24
- [x] CHK003 Is it said that nothing changes in what is sent, refused or stopped? [Completeness, Spec §FR-005] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-005 (spec.md:99)
- [x] CHK004 Is it said what a screen reader reads? [Completeness, Spec §FR-007] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-007 (spec.md:101)

## Requirement Clarity

- [x] CHK005 Is it clear that "Not chosen yet" is no entry, and why? [Clarity, Spec §FR-002, §Clarifications] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-002 (spec.md:96) and spec.md:39-40
- [x] CHK006 Is it clear which uses of the word "Offline" are not the network mode and stay? [Clarity, Spec §Assumptions] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): assumption spec.md:122-123

## Requirement Consistency

- [x] CHK007 Do the new texts, the note and the line in the send window say the same about Claude Code? [Consistency, Spec §The gap today, §US1] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): table :22, note :29 and US1/AC4 (:64) say the same: Claude Code sends before a choice
- [x] CHK008 Does the rule for a mode that can no longer be read go together with MG-4379? [Consistency, Spec §FR-006] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-006 (spec.md:100), edge spec.md:88 and :120: a lost mode shows Offline as in MG-4379

## Acceptance Criteria Quality

- [x] CHK009 Can every criterion be counted without judgement? [Measurability, Spec §SC-001..003] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): SC-001 (spec.md:113) to SC-003 (spec.md:115) are counts (0, 3 of 3, 0)
- [x] CHK010 Does each requirement have a scenario, a criterion or a named document? [Measurability, Spec §FR-001..009] -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-009 (no provider, no real program in the tests) had no criterion; SC-004 added; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-001, 007: US1-1; FR-002, 003: US2 1-2, SC-002; FR-004: SC-001 and the table; FR-005: SC-003; FR-006: edge case :88; FR-008: the two pages named in :125; FR-009: SC-004 (:116).

## Edge Case Coverage

- [x] CHK011 Are the list closed without a pick, the second program and the restart covered? [Coverage, Spec §Edge Cases, §US2] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): edges spec.md:86-87 and US2/AC1 (restart)
