# No Lost Song Checklist: Another song asks first when the song in the window is unsaved

**Purpose**: Unit tests for the requirements: is every way, answer and failure described so that no song can be lost unseen?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Ownership**: a reader who did not write the spec judges the boxes. `[x]` means that the requirement is written well enough, not
that the program does it. `/speckit-implement` reads the boxes and does not change them.

## Requirement Completeness

- [ ] CHK001 Are all ways on which another song enters the window named one by one? [Completeness, Spec §FR-001]
- [ ] CHK002 Is it defined what is asked on a way that is added later? [Completeness, Spec §FR-002]
- [ ] CHK003 Is everything named that Cancel must leave alone (song, Undo and Redo, star, file path, journal)? [Completeness, Spec §FR-003]
- [ ] CHK004 Is it defined what the person is told after Cancel, after a failed Save and for a kept AI song? [Completeness, Spec §FR-003, §FR-004, §FR-010]
- [ ] CHK005 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-014]

## Requirement Clarity

- [ ] CHK006 Is "unsaved song" defined so that two readers would choose the same songs? [Clarity, Spec §Words] -> wrong (small) on reader GG round 2 at 689a04e588, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs-2.md: after File > New, Undo and Redo give a new token (document.cpp undo/redo ++legacySeq_; mainwindow.cpp:3238), so the studio asks; Words and FR-007 now say "as long as nothing was changed, undone or redone"; open for a second look
- [ ] CHK007 Is it clear which changes of the song are "another song" and which are one step of Undo? [Clarity, Spec §Words]
- [ ] CHK008 Are the ways that keep the Undo history and those that end it told apart by name? [Clarity, Spec §US3, §FR-005]
- [ ] CHK009 Is the moment of the question in File > New song... defined? [Clarity, Spec §FR-013, §Clarifications]

## Requirement Consistency

- [ ] CHK010 Do the requirement on when nothing is asked and the edge case of a damaged folder agree? [Consistency, Spec §FR-007, §Edge Cases]
- [ ] CHK011 Do the rules for the journal agree for Save, Discard with Undo and Discard without Undo? [Consistency, Spec §FR-003, §FR-012]
- [ ] CHK012 Is the handling of a folder song consistent between the edge cases and the requirement on waiting edits? [Consistency, Spec §FR-009]

## Acceptance Criteria Quality

- [ ] CHK013 Can each success criterion be counted without knowing the program's inside? [Measurability, Spec §SC-001 to §SC-005]
- [ ] CHK014 Does every requirement have a scenario, an edge case or a criterion that would show it as broken? [Traceability, Spec §FR-001 to §FR-014]

## Scenario and Edge Case Coverage

- [ ] CHK015 Is it defined what happens when saving fails, and when no file is chosen? [Exception Flow, Spec §US2]
- [ ] CHK016 Is it defined what happens when the other song cannot be opened after Discard? [Exception Flow, Spec §Edge Cases]
- [ ] CHK017 Is it defined what happens when the song shown changes while the question or the file choice is open? [Edge Case, Spec §FR-008]
- [ ] CHK018 Is it defined where a paid AI song is before, during and after the question, for each answer? [Coverage, Spec §FR-010, §US4]
- [ ] CHK019 Is it excluded that a journal of another window is deleted? [Edge Case, Spec §FR-012]

## Non-Functional Requirements

- [ ] CHK020 Is the use by keyboard defined (default answer, Escape)? [Accessibility, Spec §FR-006]
- [ ] CHK021 Is it stated that nothing is sent, resent or switched to another provider by this feature? [Privacy, Spec §Assumptions]

## Dependencies & Assumptions

- [ ] CHK022 Are the neighbouring ids that are not built here named, with what they keep? [Dependency, Spec §Assumptions]

## Notes

- 22 items; all open when written.
