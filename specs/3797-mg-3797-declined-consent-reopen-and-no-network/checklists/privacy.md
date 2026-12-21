# Privacy Checklist: Reopening after a declined AI offer, and no contact from ordinary actions

**Purpose**: Check how well the requirements for prompts, contact counts, key lookups, the tour and the song are written
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written. It does not mean that code exists or works.

## Requirement Completeness

- [x] CHK001 Are all windows that must not appear after a restart named (key, consent, tour)? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK002 Is it specified what of the song must be the same after the restart? [Completeness, Spec §FR-003]
- [x] CHK003 Is it specified that a decline is not a permanent refusal? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK004 Is the idle time after the restart given as a number? [Clarity, Spec §US1]
- [x] CHK005 Is every counted kind of contact listed by name? [Clarity, Spec §FR-006]
- [x] CHK006 Is "guide" defined, so that it is clear which windows count? [Clarity, Spec §Assumptions]
- [x] CHK007 Is "silent credential probe" defined, and is the lookup at the start of the studio placed inside or outside the rule? [Ambiguity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 Do the tour rules here agree with the existing rule that a declined or skipped tour is not offered again? [Consistency, Spec §FR-002]
- [x] CHK009 Do the restart rules agree with the consent rules of the offline default? [Consistency, Spec §FR-008]

## Acceptance Criteria Quality

- [x] CHK010 Does each criterion name the test that decides it and what makes it fail? [Measurability, Spec §SC-001, §SC-002]
- [x] CHK011 Is it required that a fault in one action cannot be hidden by the other actions? [Measurability, Spec §FR-007]

## Scenario and Edge Case Coverage

- [x] CHK012 Are a damaged project file and one that names a provider covered? [Coverage, Spec §US2]
- [x] CHK013 Is the case of a key stored before the decline covered? [Edge Case, Spec §Edge Cases]
- [x] CHK014 Is it defined what is recorded when the studio closes, or crashes, while the tour is open? [Edge Case, Spec §Edge Cases]

## Dependencies and Assumptions

- [x] CHK015 Is it stated that no real key store and no provider is used by the tests? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these marks and does not change them.
- Reviewed on 2026-12-20, item by item against the spec. 12 items held as written. Three did not and the spec was changed
  first: CHK004 (idle time is now 2 seconds), CHK007 (an edge case said the restart uses a stored key "for nothing", which
  contradicted the lookup at the start), CHK014 (the crash case was only in research.md).
