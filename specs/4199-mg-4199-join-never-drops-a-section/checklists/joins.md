# Joins Checklist: Joining a continued song never drops a section (MG-4199)

**Purpose**: are the requirements for holding, restarting, recording and earlier songs complete, clear and consistent?
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write
the specification judges them.

## Requirement Completeness

- [ ] CHK001 Is it stated what happens to the text of a held song, and that no line is taken out? [Completeness, Spec §FR-001, §FR-008]
- [ ] CHK002 Are the contents of the reason specified well enough for a person to find the section? [Completeness, Spec §FR-002]
- [ ] CHK003 Is it specified what a record must say about a restart, in runs with and without `allow_continuation`? [Completeness, Spec §FR-005]
- [ ] CHK004 Is it specified what a person can do with a song that this rule holds? [Completeness, Spec §Edge Cases]
- [ ] CHK005 Are the documents that must change named? [Completeness, Spec §FR-010]

## Requirement Clarity

- [ ] CHK006 Is "lines that come again" defined so that two readers find the same lines? [Clarity, Spec §Key Entities, §FR-001]
- [ ] CHK007 Is "first line with text of the whole answer" clear when the first reply holds no text? [Clarity, Spec §FR-005]
- [ ] CHK008 Is "whole song" defined by lines that can be looked up? [Clarity, Spec §FR-005]
- [ ] CHK009 Is the lower limit for repeated text given as a number, and does the spec say what happens below it? [Clarity, Spec §FR-001]

## Requirement Consistency

- [ ] CHK010 Do the hold and the restart have a stated order, so that they cannot contradict each other? [Consistency, Spec §FR-001, §FR-005]
- [ ] CHK011 Do the requirements agree with MG-3912 FR-028 after its amendment? [Consistency, Spec §FR-004, §FR-010]
- [ ] CHK012 Is the case of the cut between `CHART` and `SONG` the same in the story, the clarification and the requirement? [Consistency, Spec §Story 3, §FR-007]

## Acceptance Criteria Quality

- [ ] CHK013 Does each requirement have a scenario or a criterion that can be measured? [Measurability, Spec §FR-001..011]
- [ ] CHK014 Is the starting value for "3 wrong cuts" named with its source? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [ ] CHK015 Are a cut with a line break, one without it and one inside a section line all covered? [Coverage, Spec §Story 1]
- [ ] CHK016 Is it clear what happens with three or more replies? [Coverage, Spec §Edge Cases]
- [ ] CHK017 Is a restart that was itself cut short covered? [Coverage, Spec §FR-006]

## Dependencies and Assumptions

- [ ] CHK018 Is it stated who made the ruling and what it replaces? [Assumption, Spec §Assumptions]
- [ ] CHK019 Is the way to list earlier songs clear, with who reads which run folders and that nothing is written there? [Dependency, Spec §FR-009]
