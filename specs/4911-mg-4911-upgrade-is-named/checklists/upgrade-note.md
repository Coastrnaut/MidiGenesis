# Upgrade Note Checklist: The upgrade of a song and its safety copy are named

**Purpose**: Review whether the requirements for the note, the refusal and the import list are complete, clear and measurable
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: This checklist is reviewer-owned. `[x]` means that the reviewer found the requirements-quality criterion satisfied; it does not mean that implementation work is complete.

## Requirement Completeness

- [x] CHK001 Are all kinds of programs that can upgrade a song named in the requirement for the note? [Completeness, Spec §FR-001, §US1]
- [x] CHK002 Are the exact words of each new text given? [Completeness, New wording]

## Requirement Clarity

- [x] CHK003 Is it clear where the note appears and how often? [Clarity, Spec §FR-001, §FR-002, Clarifications]
- [x] CHK004 Is it unambiguous when a version-0 value counts as applied and when as lost? [Clarity, Spec §FR-005, Edge Cases]

## Requirement Consistency

- [x] CHK005 Does the refusal of a reading open agree with the answers that MG-4909 gives for `health` and `validate`? [Consistency, Spec §US2]

## Acceptance Criteria Quality

- [x] CHK006 Can each success criterion be measured in a test? [Measurability, Spec §SC-001 to §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK007 Are the cases without a note (current format, failed open) specified? [Coverage, Edge Cases]
- [x] CHK008 Is the part that no test covers named as an assumption? [Assumption, Assumptions]

## Notes

- Ticked by hand on 2026-12-29 from the outside reader's written report (a23c, closeout/reads-g18-group4.md: items read at da567d882a, the
  changed sentences at d1defdcee4).
- `/speckit-implement` reads checklist state but does not modify markers.
