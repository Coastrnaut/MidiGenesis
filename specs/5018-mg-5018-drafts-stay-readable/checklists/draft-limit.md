# Draft limit Checklist: Drafts that are stored can be read again

**Purpose**: Requirements quality for which drafts are taken, refused and read again
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Ownership**: A reviewer ticks an item when the requirement is written well enough. `[x]` doesn't mean that anything is implemented.

## Requirement Completeness

- [ ] CHK001 Is it specified what is measured, and that it is all drafts of a branch together? [Completeness, Spec §FR-001]
- [ ] CHK002 Is it specified what stays stored, what stays in the window and what the person is told after a refusal? [Completeness, Spec §FR-002]
- [ ] CHK003 Are the places named where a person reads the refusal, with the wording? [Completeness, contracts/draft-limit.md]

## Requirement Clarity

- [ ] CHK004 Is "stored form" defined so that someone without knowledge of the format can tell why a text got longer? [Clarity, Spec §User Scenarios]
- [ ] CHK005 Is "doesn't make the stored form longer" clear for a text whose length stays the same? [Clarity, Spec §FR-003, Edge Cases]

## Requirement Consistency

- [ ] CHK006 Do the limit for writing and the limit for reading agree, so that everything that is taken can be read? [Consistency, Spec §FR-001, §FR-004]
- [ ] CHK007 Does the exception for a branch above the limit agree with the refusal of longer texts? [Consistency, Spec §FR-001, §FR-003]

## Acceptance Criteria Quality

- [ ] CHK008 Can "0 of the drafts that were taken are missing" be measured from the scenarios alone? [Measurability, Spec §SC-001]
- [ ] CHK009 Are the kinds of characters listed for which the lengths must agree? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK010 Are requirements defined for drafts from an earlier version at their longest? [Coverage, Spec §FR-004, §SC-003]
- [ ] CHK011 Is it specified what an earlier version sees in a song that this version stored? [Coverage, Spec §Edge Cases]
- [ ] CHK012 Is it said what happens to a stored text that no version could have written? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 Is it said what happens to a refused text at a switch and at a close? [Coverage, Spec §User Story 1, Assumptions]

## Dependencies & Assumptions

- [ ] CHK014 Is the loss that an earlier version has already caused named as out of scope, with the reason? [Assumption, Spec §Clarifications]
- [ ] CHK015 Is the choice between a measured form and a higher limit documented with its consequence? [Assumption, Spec §Clarifications]

## Notes

- `/speckit-implement` reads the state of this list and doesn't change it.
