# File Safety Checklist: MIDI is never written over a project, plan or chart

**Purpose**: Judge whether the requirements say completely and clearly which files are protected and how a refusal reads
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

**Ownership**: a box is ticked only by a reader who didn't write this, with a report as the source (TICK-RULE.md). A tick judges the text, not the program.

## Requirement Completeness

- [x] CHK001 Are all commands named that write MIDI to a name given by the person? [Completeness, Spec §FR-005]
- [x] CHK002 Is it said how a project is recognised when its name doesn't tell? [Completeness, Spec §Clarifications]
- [ ] CHK003 Are the files that stay unprotected named, with the feature that owns them? [Completeness, Spec §Assumptions]

## Requirement Clarity

- [x] CHK004 Is it clear that the ending counts in capital letters too, and when the file doesn't exist? [Clarity, Spec §FR-001]
- [x] CHK005 Is each part of the message required, including the way on? [Clarity, Spec §FR-004]
- [x] CHK006 Is "nothing written" defined for a command with several output files? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK007 Do the exit code and the order of the messages agree with MG-4755? [Consistency, Spec §Clarifications]
- [x] CHK008 Do the rules agree with the commands that save a project or a chart under such a name on purpose? [Consistency, Spec §User Story 3]

## Edge Case Coverage

- [ ] CHK009 Are links, damaged projects, unreadable files and folders addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK010 Is the case of several port files addressed, whose names the program makes? [Coverage, Contract]

## Acceptance Criteria Quality

- [x] CHK011 Can both success criteria be measured, each with a fault that must turn the test red? [Measurability, Spec §SC-001, §SC-002]
