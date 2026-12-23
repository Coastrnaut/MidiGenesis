# Joins Checklist: Joining a continued song never drops a section (MG-4199)

**Purpose**: are the requirements for holding, restarting, recording and earlier songs complete, clear and consistent?
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write
the specification judges them.

## Requirement Completeness

- [X] CHK001 Is it stated what happens to the text of a held song, and that no line is taken out? [Completeness, Spec §FR-001, §FR-008] (met: spec.md:119-121 and 132, judged by the independent reader 2026-12-23)
- [X] CHK002 Are the contents of the reason specified well enough for a person to find the section? [Completeness, Spec §FR-002] (met: spec.md:122 and 109, judged by the independent reader 2026-12-23)
- [X] CHK003 Is it specified what a record must say about a restart, in runs with and without `allow_continuation`? [Completeness, Spec §FR-005] (met: spec.md:125-127, judged by the independent reader 2026-12-23)
- [X] CHK004 Is it specified what a person can do with a song that this rule holds? [Completeness, Spec §Edge Cases] (met: spec.md:112 and 50-51, judged by the independent reader 2026-12-23)
- [X] CHK005 Are the documents that must change named? [Completeness, Spec §FR-010] (met: spec.md:135, judged by the independent reader 2026-12-23)

## Requirement Clarity

- [X] CHK006 Is "lines that come again" defined so that two readers find the same lines? [Clarity, Spec §Key Entities, §FR-001] (met: spec.md:140 and 119-121, judged by the independent reader 2026-12-23)
- [X] CHK007 Is "first line with text of the whole answer" clear when the first reply holds no text? [Clarity, Spec §FR-005] (met: spec.md:22-23 and 125, it is the first line with text of the whole answer, not of the first reply, judged by the independent reader 2026-12-23)
- [X] CHK008 Is "whole song" defined by lines that can be looked up? [Clarity, Spec §FR-005] (met: spec.md:125-126, a `SONG` line and `END OF SONG`, judged by the independent reader 2026-12-23)
- [X] CHK009 Is the lower limit for repeated text given as a number, and does the spec say what happens below it? [Clarity, Spec §FR-001] (met: spec.md:120-121 and 107, 12 characters, judged by the independent reader 2026-12-23)

## Requirement Consistency

- [X] CHK010 Do the hold and the restart have a stated order, so that they cannot contradict each other? [Consistency, Spec §FR-001, §FR-005] (met: spec.md:127 and 108, judged by the independent reader 2026-12-23)
- [X] CHK011 Do the requirements agree with MG-3912 FR-028 after its amendment? [Consistency, Spec §FR-004, §FR-010] (met: spec.md:119-124 and amendments/002.md:8-9 in the folder of MG-3912, judged by the independent reader 2026-12-23)
- [X] CHK012 Is the case of the cut between `CHART` and `SONG` the same in the story, the clarification and the requirement? [Consistency, Spec §Story 3, §FR-007] (met: spec.md:24-25, 86-87 and 129-131 say the same, judged by the independent reader 2026-12-23)

## Acceptance Criteria Quality

- [X] CHK013 Does each requirement have a scenario or a criterion that can be measured? [Measurability, Spec §FR-001..011] (met: spec.md:42-51, 65, 80-87, 101-102 and 147-152; FR-008 by line 50, FR-010 by SC-005, judged by the independent reader 2026-12-23)
- [X] CHK014 Is the starting value for "3 wrong cuts" named with its source? [Measurability, Spec §SC-001] (met: spec.md:147 and 9-10, the damage test of MG-4182, judged by the independent reader 2026-12-23)

## Scenario and Edge Case Coverage

- [X] CHK015 Are a cut with a line break, one without it and one inside a section line all covered? [Coverage, Spec §Story 1] (met: spec.md:42, 44 and 110-111, judged by the independent reader 2026-12-23)
- [X] CHK016 Is it clear what happens with three or more replies? [Coverage, Spec §Edge Cases] (met: spec.md:113, judged by the independent reader 2026-12-23)
- [X] CHK017 Is a restart that was itself cut short covered? [Coverage, Spec §FR-006] (met: spec.md:128 and 83, judged by the independent reader 2026-12-23)

## Dependencies and Assumptions

- [X] CHK018 Is it stated who made the ruling and what it replaces? [Assumption, Spec §Assumptions] (met: spec.md:156-157, judged by the independent reader 2026-12-23)
- [X] CHK019 Is the way to list earlier songs clear, with who reads which run folders and that nothing is written there? [Dependency, Spec §FR-009] (met: spec.md:133-134, 101-102 and 160, judged by the independent reader 2026-12-23)
