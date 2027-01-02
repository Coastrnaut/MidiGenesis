# Privacy Wording Checklist: "Delete all records" names the records of Claude requests that stay

**Purpose**: Test whether the requirements say fully and clearly what stays after deleting, where, and why
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Note**: This checklist belongs to the reviewer. `[x]` means that the reviewer finds the requirement well written. It doesn't mean that the code is done.

## Requirement Completeness

- [ ] CHK001 Is it written down what the button promises today and what it leaves behind? [Completeness, Spec §What the button promises today]
- [ ] CHK002 Are the contents of both folders stated, with the kept answers named as plain text? [Completeness, Spec §FR-002, §FR-003]
- [ ] CHK003 Is a reason given for each folder that stays, or a way to delete its contents? [Completeness, Spec §FR-002, §FR-003]

## Requirement Clarity

- [ ] CHK004 Is it clear at which three moments the person is told: before, in the question, and in the result? [Clarity, Spec §FR-001, §FR-004, §FR-005]
- [ ] CHK005 Is "holds records" defined, so that an empty folder and a title file alone don't count? [Clarity, Spec §Edge Cases]
- [ ] CHK006 Is the exact wording fixed in one place? [Clarity, contracts/texts.md]

## Requirement Consistency

- [ ] CHK007 Do "nothing is changed" and the removal of the song's title fit together? [Consistency, Spec §FR-007, §SC-002]
- [ ] CHK008 Do the window, the button's description and the privacy guide have to say the same? [Consistency, Spec §FR-009]
- [ ] CHK009 Does the choice to name and not to delete fit the cost limit and MG-4776? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK010 Can each success criterion be measured by a count? [Measurability, Spec §SC-001 to §SC-003]

## Scenario Coverage

- [ ] CHK011 Are the songs without such a folder covered, with today's texts? [Coverage, Spec §FR-006]
- [ ] CHK012 Is it covered that another song's folder isn't named? [Coverage, Spec §User Story 2]

## Edge Case Coverage

- [ ] CHK013 Is it stated what is said when a folder can't be looked at? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Are a read-only song and a song without records inside covered? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK015 Are the limits for the texts stated: no key, no title, no words of a request? [Privacy, Spec §FR-010]
- [ ] CHK016 Are plain text, screen reader and copying the path required? [Accessibility, Spec §FR-008]

## Dependencies & Assumptions

- [ ] CHK017 Are the records that this feature doesn't name listed, with where the person can read about them? [Assumption, Spec §Assumptions]

## Notes

- An outside judge reads and ticks these items. `/speckit-implement` reads them and doesn't change them.
