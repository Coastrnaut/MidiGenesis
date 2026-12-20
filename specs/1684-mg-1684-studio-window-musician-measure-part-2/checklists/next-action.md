# Next-Action State Requirements Quality Checklist: MG-1684

**Purpose**: Unit tests for the requirements of the composer view's next action
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement quality met; it does not mean the work is done. `/speckit-implement`
reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 - Is the offered action defined for every journey state, including the return after the song is emptied? [Completeness, Spec §Already met, §FR-001, contracts/next-action.md]
- [x] CHK002 - Is it stated which actions need notes in the song (Listen, Open in Edit, Export MIDI)? [Completeness, Spec §FR-001]
- [x] CHK003 - Is the status text on the return stated? [Completeness, Spec §FR-005]
- [x] CHK004 - Is the already-met part named with its evidence? [Completeness, Spec §Already met]

## Requirement Clarity

- [x] CHK005 - Is "the minimum window size" given as a number? [Clarity, Spec §Assumptions]
- [x] CHK006 - Is "overflow" or "clipped text" defined in a checkable way? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is "composer view" tied to one page, with the AI flow excluded? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK008 - Do the Failed and Cancelled states follow a consistent rule with the emptied-song rule? [Consistency, Spec §Clarifications]
- [x] CHK009 - Does the "brief stays typed" requirement agree with the return to Ready or Empty? [Consistency, Spec §FR-003, US1 scenario 4]

## Scenario and Edge Case Coverage

- [x] CHK010 - Are emptied-while-creating and notes-return-after-emptying cases defined? [Edge Case, Spec §Edge Cases]
- [x] CHK011 - Is a long brief at the minimum size covered? [Edge Case, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK012 - Is the acceptance test named, with measurable outcomes (100% of states, 0 clipped texts)? [Measurability, Spec §SC-001..003]
- [x] CHK013 - Is the offline, no-provider condition of the test stated? [Assumption, Spec §SC-003]

## Notes

- Reviewed by the feature agent before analyze.
