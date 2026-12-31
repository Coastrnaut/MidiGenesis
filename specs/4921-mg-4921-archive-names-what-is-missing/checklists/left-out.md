# Left-Out Requirements Checklist: MG-4921 an archive names what is missing

**Purpose**: Unit tests for the requirements: what counts as left out, what happens at each limit, whether every route says the same
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Review Ownership**: reviewer-owned. `[x]` means the reviewer found the requirement well written; it does not mean that code is
done. Every box is left open for an outside judge.

## Requirement Completeness

- [ ] CHK001 Is it defined for every kind of branch whether it gets a readable copy and whether it is named? [Completeness, Spec §FR-001, §FR-002, data-model.md]
- [ ] CHK002 Is every limit of the export, the import and the check listed, with what happens at it? [Completeness, Spec §FR-006, research.md]
- [ ] CHK003 Are the three export routes and the check all named, with what each says? [Completeness, Spec §FR-003..FR-005, contracts/left-out.md]

## Requirement Clarity

- [ ] CHK004 Is it clear when a limit stops the export and when a part is left out instead? [Clarity, Spec §FR-006, §FR-007, §Clarifications]
- [ ] CHK005 Is the message for more than 10 names specified, in text and in JSON? [Clarity, Spec §FR-003, contracts/left-out.md]

## Requirement Consistency

- [ ] CHK006 Do the exit codes agree with "no music is lost" and between the two command lines? [Consistency, Spec §FR-004, contracts/left-out.md]
- [ ] CHK007 Does the unchanged archive format (FR-009) agree with the changed choice of branches (FR-001)? [Consistency, Spec §FR-001, §FR-009, §SC-004]

## Acceptance Criteria Quality

- [ ] CHK008 Can each success criterion be decided from files, exit codes and messages, also for limits too large to reach in a test? [Measurability, Spec §SC-001..SC-005, §User Story 2]

## Scenario and Edge Case Coverage

- [ ] CHK009 Are archives of earlier versions and archives without any readable copy covered? [Coverage, Spec §Edge Cases]
- [ ] CHK010 Is it specified that a refusal leaves the song, an earlier archive and the folder unchanged? [Coverage, Spec §FR-006, §SC-003]

## Dependencies and Assumptions

- [ ] CHK011 Is the boundary with MG-4922 stated, now that a too large list of notes no longer stops the export? [Assumption, Spec §Assumptions, §Edge Cases]

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
