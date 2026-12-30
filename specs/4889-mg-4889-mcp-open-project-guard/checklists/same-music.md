# Same Music Checklist: One plan is the same music through every door

**Purpose**: Check the quality of the requirements for equal notes at every door and for songs that must not change
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: This checklist belongs to its reviewer. `[x]` means that the reviewer finds the requirement well written; it does not
mean that the work is done.

## Requirement Completeness

- [ ] CHK001 Are all doors that turn a plan into a new song named? [Completeness, Spec §FR-002]
- [ ] CHK002 Is it specified what the answer names for each repair? [Completeness, Spec §FR-003]
- [ ] CHK003 Is the opening of a changed file covered as well as the first opening? [Coverage, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK004 Is "the same notes" given a condition for switches and seed? [Clarity, Spec §FR-002]
- [ ] CHK005 Is it clear when the new field is absent? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK006 Does "no stored song changes" agree with the new revision id of an opened plan with a stuck line? [Consistency, Spec §FR-005, §Assumptions]
- [ ] CHK007 Is the case of a person who turned the guard off at another door settled? [Conflict, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK008 Can each success criterion be counted? [Measurability, Spec §SC-001 to §SC-004]
- [ ] CHK009 Is the evidence for "no golden song changes" stated, with what remains to be shown by a build? [Assumption, Spec §SC-004]
