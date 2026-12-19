# Notice-to-handoff requirements checklist: MG-1289

**Purpose**: Unit tests for the requirements of reaching the handoff from the failure notice
**Created**: 2026-12-18

`[x]` means the reviewer judged the requirement text satisfactory; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the entry point (which notice, which action, which selection) specified? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the dialog's initial session, role scope and target specified? [Completeness, Spec §FR-002, Clarifications]
- [x] CHK003 - Is "unfinished" defined by task states, and are finished tasks' treatment stated? [Clarity, Spec §FR-003]
- [x] CHK004 - Are keyboard and screen-reader requirements stated for the new action? [Gap, Accessibility]

## Requirement Clarity

- [x] CHK005 - Is "dispatch" defined so "no dispatch to the finished role" is checkable? [Clarity, Spec §Assumptions]
- [x] CHK006 - Is "the song finishes" defined measurably? [Clarity, Spec §SC-003]
- [x] CHK007 - Is "unreachable dialog" defined with a concrete detectable condition and message? [Clarity, Spec US2, Clarifications]

## Requirement Consistency

- [x] CHK008 - Do the notice path and the dialog's existing consent/budget rules agree (offline: none; provider: unchanged)? [Consistency, Spec §FR-004, Clarifications]
- [x] CHK009 - Is "the handoff restarts nothing" (MG-461) consistent with "the song finishes"? [Consistency, Clarifications]

## Scenario and Edge Case Coverage

- [x] CHK010 - Are offers without a session, no selection and read-only projects covered? [Coverage, Spec §Edge Cases]
- [x] CHK011 - Is the unknown-request-outcome task case covered? [Coverage, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK012 - Are the moved ids stated exactly (2 of 3, which ones)? [Measurability, Spec §SC-001]
- [x] CHK013 - Is the planted unwired notice stated with its pass condition? [Acceptance, Spec §SC-004]

## Privacy

- [x] CHK014 - Is it stated that nothing is sent and no provider target is added on this path? [Privacy, Spec §FR-004, Clarifications]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
