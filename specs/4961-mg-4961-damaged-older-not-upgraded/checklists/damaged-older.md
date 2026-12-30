# Damaged Older Song Checklist: A damaged song of an older format is not upgraded by a command

**Purpose**: Review whether the requirements for the refusal, the way out and the cost are complete, clear and measurable
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: This checklist is reviewer-owned. `[x]` means that the reviewer found the requirements-quality criterion satisfied; it does not mean that implementation work is complete.

## Requirement Completeness

- [x] CHK001 Do the requirements cover every kind of program that opens a song for writing? [Completeness, Spec §FR-001, Edge Cases]
- [x] CHK002 Are the exact words of each new text given, with what is damaged and how to restore? [Completeness, Spec §FR-003, New wording]

## Requirement Clarity

- [x] CHK003 Is it clear what "the whole check" covers and what it leaves out? [Clarity, Spec §FR-001, Assumptions]
- [x] CHK004 Is it clear which commands can read an older song and which refuse it? [Clarity, Spec §FR-004, Edge Cases]

## Requirement Consistency

- [x] CHK005 Does the spec agree with MG-4947 about the altered record and with MG-4911 about commands that only read? [Consistency, Edge Cases, Clarifications]

## Acceptance Criteria Quality

- [x] CHK006 Can "changes nothing" and "the same music" be measured? [Measurability, Spec §SC-001, §SC-002]
- [x] CHK007 Is the cost of the check stated with numbers, how they were measured and what they leave out? [Measurability, Cost of the check, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK008 Is the way to the music without a backup specified, also when the wanted version is damaged? [Coverage, Recovery, Spec §US2, §FR-005]
- [x] CHK009 Are a busy song, a song open elsewhere and too little room for the copy specified? [Coverage, Edge Cases]

## Notes

- Ticked by hand on 2026-12-29 from the outside reader's written report (a23c, closeout/reads-g18-group4.md: items read at da567d882a, the
  changed sentences at d1defdcee4).
- `/speckit-implement` reads checklist state but does not modify markers.
