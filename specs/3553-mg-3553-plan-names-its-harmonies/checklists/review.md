# Review Checklist: A plan declares a harmony before it uses it

**Purpose**: Quality of the requirements: what stays the same, refusals, what the person is told, and whether it can be decided
**Created**: 2026-12-13 with `/speckit-checklist`
**Feature**: [spec.md](../spec.md)

**Note**: An item is ticked when the requirement is well written, not when the work is done.

## Requirement Completeness

- [x] CHK001 Is each request named that changes, and each that stays the same? [Completeness, Spec §FR-004]
- [x] CHK002 Is the reason given with its limits, so that nobody takes it for a proven benefit? [Assumption, Spec §Input]

## Requirement Clarity

- [x] CHK003 Is the end of a long list of names exact? [Clarity, Spec §Clarifications]
- [x] CHK004 Is it clear that the program never puts a name in? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK005 Do FR-002 and the "did you mean" hint agree on what comes first? [Consistency, Spec §Edge Cases]

## Scenario Coverage

- [x] CHK006 Are a plan without harmonies, an unnamed harmony and a track that follows a harmony covered? [Coverage, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK007 Can the criteria be decided without a real model? [Measurability, Spec §SC-001, §SC-002]

## Questions added in the run of its own (2026-12-13)

- [x] CHK008 Does the limit of the list say whether separators and the words at its end count? [Clarity, Spec Clarifications]
- [x] CHK009 Is it said which way of asking counts as a request of the app, also when the person sends the text by hand? [Clarity, Spec FR-001]

## Notes

Reviewed on 2026-12-13, each item against spec, plan and contracts. CHK003 and CHK005 were open at first: the list has an exact limit, and the spec had the order of list and hint the wrong way round. All others were met as written.

Run of its own on 2026-12-13, every item from the start, against the spec, the contract and the code. CHK008 and CHK009 were open: the contract now answers both. All others are met.
