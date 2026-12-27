# No Lost Song Checklist: Closing with Save keeps the song you chose to save

**Purpose**: Check whether the requirements say completely, clearly and without contradiction how a song is kept when it is saved while closing, before
File > New, and on the first Save
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that an independent reader found the requirement well written. It does not mean that the work is done. The builder ticks nothing here.

## Requirement Completeness

- [ ] CHK001 Are all ways that save a song without a file named? [Completeness, Spec §FR-001]
- [ ] CHK002 Is it specified what stays when the song changed meanwhile (file, window, song shown, star, Undo, journal)? [Completeness, Spec §FR-003]
- [ ] CHK003 Are the words specified for each of the four ways? [Completeness, Spec §FR-004]
- [ ] CHK004 Is it specified what happens when no file is chosen or the file cannot be written while closing? [Completeness, Spec §FR-006]
- [ ] CHK005 Are the other places that ask for a file and then write listed, each with what it writes? [Completeness, Spec §FR-010]
- [ ] CHK006 Is the user guide named? [Completeness, Spec §FR-009]

## Requirement Clarity

- [ ] CHK007 Is "the song changes meanwhile" defined, including a step back to the same music? [Clarity, Spec §Words]
- [ ] CHK008 Is it clear when an answer to a question does not count? [Clarity, Spec §FR-005]
- [ ] CHK009 Is "lose something" clear enough to judge each row of the list? [Clarity, Spec §FR-010]

## Requirement Consistency

- [ ] CHK010 Do the words of File > New agree with MG-1672, and is the one exception named? [Consistency, Spec §Clarifications, §FR-006]
- [ ] CHK011 Do the requirements agree with MG-4349 for a changed song and for its words? [Consistency, Spec §FR-001, §FR-004]
- [ ] CHK012 Do FR-007 and FR-008 agree with "as today" for a song with a file and for a song in a song folder? [Consistency, Spec §FR-007, §FR-008]

## Acceptance Criteria Quality

- [ ] CHK013 Can each success criterion be counted at the window without looking into the program? [Measurability, Spec §SC-001 to §SC-005]
- [ ] CHK014 Does every requirement have a scenario, an edge case or a criterion that would show it as broken? [Traceability, Spec §FR-001 to §FR-010]

## Scenario and Edge Case Coverage

- [ ] CHK015 Is a change while the question is open told apart from a change while the file window is open? [Coverage, Spec §US1 scenarios 1 and 5]
- [ ] CHK016 Is it specified what the next close does after a refused one? [Coverage, Spec §US1 scenario 2]
- [ ] CHK017 Is it specified what happens to an existing file that was chosen? [Edge Case, Spec §Edge Cases]
- [ ] CHK018 Is it specified what happens when the song changes more than once? [Edge Case, Spec §Edge Cases]
- [ ] CHK019 Is it specified which message comes when the song changed and no file was chosen? [Edge Case, Spec §Clarifications]

## Dependencies & Assumptions

- [ ] CHK020 Are the features that this one builds on named, and what is left out? [Assumption, Spec §Assumptions]
- [ ] CHK021 Is it stated that nothing is sent to an AI and that no message holds song text? [Assumption, Spec §Assumptions]
