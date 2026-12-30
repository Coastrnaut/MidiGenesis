# Library Checklist: The song library finds a song of an older format where it lies

**Purpose**: Review whether the requirements for listing and finding older songs are complete, clear and measurable
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: This checklist is reviewer-owned. `[x]` means that the reviewer found the requirements-quality criterion satisfied; it does not mean that implementation work is complete.

## Requirement Completeness

- [x] CHK001 Are all library commands that read a song named in the requirements? [Completeness, Spec §FR-001]
- [x] CHK002 Are all facts that an entry shows named for an older song? [Completeness, Spec §FR-001, data-model.md]

## Requirement Clarity

- [x] CHK003 Is it unambiguous which place the library names when a copy exists elsewhere? [Clarity, Spec §FR-002, §US1]
- [x] CHK004 Is it clear what "changes nothing" covers? [Clarity, Spec §FR-003, §US2]

## Requirement Consistency

- [x] CHK005 Do the contract's answers agree with the scenarios and with today's words? [Consistency, contracts/library-answers.md, Assumptions]

## Acceptance Criteria Quality

- [x] CHK006 Can "like any other song" be measured? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK007 Are another song at the remembered place, an unreadable record and an upgrade meanwhile specified? [Coverage, Spec §US1, Edge Cases]
- [x] CHK008 Is the limit (a busy or damaged song at its place still counts as not there) stated openly? [Boundary, Edge Cases, Clarifications]

## Notes

- Ticked by hand on 2026-12-29 from the outside reader's written report (a23c, closeout/reads-g18-group4.md: items read at da567d882a, the
  changed sentences at d1defdcee4).
- `/speckit-implement` reads checklist state but does not modify markers.
