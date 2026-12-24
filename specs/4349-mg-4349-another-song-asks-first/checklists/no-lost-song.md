# No Lost Song Checklist: Another song asks first when the song in the window is unsaved

**Purpose**: Unit tests for the requirements: is every way, answer and failure described so that no song can be lost unseen?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Ownership**: a reader who did not write the spec judges the boxes. `[x]` means that the requirement is written well enough, not
that the program does it. `/speckit-implement` reads the boxes and does not change them.

## Requirement Completeness

- [x] CHK001 Are all ways on which another song enters the window named one by one? [Completeness, Spec §FR-001] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:151-154 lists each way; File > New has its own question (Assumptions)
- [x] CHK002 Is it defined what is asked on a way that is added later? [Completeness, Spec §FR-002] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-002: one place, a later way asks without code of its own
- [x] CHK003 Is everything named that Cancel must leave alone (song, Undo and Redo, star, file path, journal)? [Completeness, Spec §FR-003] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:157-159 names song, Undo/Redo, star, path and journal
- [x] CHK004 Is it defined what the person is told after Cancel, after a failed Save and for a kept AI song? [Completeness, Spec §FR-003, §FR-004, §FR-010] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:158-162 (Cancel, failed Save) and FR-010 (AI song: folder named, listed)
- [x] CHK005 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-014] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-014 names both pages; quickstart.md:150-161 and troubleshooting.md:76-77 say it

## Requirement Clarity

- [x] CHK006 Is "unsaved song" defined so that two readers would choose the same songs? [Clarity, Spec §Words] -> wrong (small) on reader GG round 2 at 689a04e588, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs-2.md: after File > New, Undo and Redo give a new token (document.cpp undo/redo ++legacySeq_; mainwindow.cpp:3238), so the studio asks; Words and FR-007 now say "as long as nothing was changed, undone or redone"; open for a second look -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:16-19 and FR-007 agree, also with mainwindow.cpp:2672 and :3519
- [x] CHK007 Is it clear which changes of the song are "another song" and which are one step of Undo? [Clarity, Spec §Words] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:21-23
- [x] CHK008 Are the ways that keep the Undo history and those that end it told apart by name? [Clarity, Spec §US3, §FR-005] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:98-101 names the three ways that keep Undo
- [x] CHK009 Is the moment of the question in File > New song... defined? [Clarity, Spec §FR-013, §Clarifications] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:41-42 (when Create song is pressed), FR-013

## Requirement Consistency

- [x] CHK010 Do the requirement on when nothing is asked and the edge case of a damaged folder agree? [Consistency, Spec §FR-007, §Edge Cases] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-007 agrees with spec.md:125-127
- [x] CHK011 Do the rules for the journal agree for Save, Discard with Undo and Discard without Undo? [Consistency, Spec §FR-003, §FR-012] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): Save :161-162, Discard with Undo :32-34, Discard without Undo FR-012: no conflict
- [x] CHK012 Is the handling of a folder song consistent between the edge cases and the requirement on waiting edits? [Consistency, Spec §FR-009] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:139-142 agrees with FR-009

## Acceptance Criteria Quality

- [x] CHK013 Can each success criterion be counted without knowing the program's inside? [Measurability, Spec §SC-001 to §SC-005] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): SC-001 to SC-005 count ways, files, questions and notes seen from outside
- [x] CHK014 Does every requirement have a scenario, an edge case or a criterion that would show it as broken? [Traceability, Spec §FR-001 to §FR-014] -> wrong, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-002 had no criterion and US4-1 left out the model of FR-011; SC-006 now names a way that only opens a project or folder, US4-1 "the AI and its model"; open for a second look -> second look right, reader VV (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-vv-verdicts.tsv): SC-006 covers FR-002, US4-1 names the model; each FR has a scenario, edge case or SC

## Scenario and Edge Case Coverage

- [x] CHK015 Is it defined what happens when saving fails, and when no file is chosen? [Exception Flow, Spec §US2] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:82-84
- [x] CHK016 Is it defined what happens when the other song cannot be opened after Discard? [Exception Flow, Spec §Edge Cases] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:126-127 and :137-138
- [x] CHK017 Is it defined what happens when the song shown changes while the question or the file choice is open? [Edge Case, Spec §FR-008] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-008, spec.md:128-131
- [x] CHK018 Is it defined where a paid AI song is before, during and after the question, for each answer? [Coverage, Spec §FR-010, §US4] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): before: FR-010; Cancel or failed Save: US4-1; Discard: the song is shown; folder fails: US4-2
- [x] CHK019 Is it excluded that a journal of another window is deleted? [Edge Case, Spec §FR-012] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-012 last sentence, spec.md:145

## Non-Functional Requirements

- [x] CHK020 Is the use by keyboard defined (default answer, Escape)? [Accessibility, Spec §FR-006] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-006 (Save default, Escape = Cancel)
- [x] CHK021 Is it stated that nothing is sent, resent or switched to another provider by this feature? [Privacy, Spec §Assumptions] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): Assumptions (no request, no resend, no switch)

## Dependencies & Assumptions

- [x] CHK022 Are the neighbouring ids that are not built here named, with what they keep? [Dependency, Spec §Assumptions] -> wrong, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): the Assumptions did not name MG-4350 and MG-4399; one sentence added; open for a second look -> second look right, reader VV (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-vv-verdicts.tsv): spec.md:206-210 names 4259, 4265, 4355, 4431, 4350, 4399 and 4049, in agreement with MG-4350 FR-007 and MG-4399

## Notes

- 22 items; all open when written.
