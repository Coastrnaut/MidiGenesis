# Lock Safety Checklist: A lock holds in a classic song as it does in a song folder

**Purpose**: Test whether the requirements say completely and clearly which changes the locks stop, and which they do not
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means that the reviewer found the requirement well written. It does not mean that the code is done.

## Requirement Completeness

- [ ] CHK001 Are all ways to change a classic song named or bounded, so that none is left without a rule? [Completeness, Spec §FR-001]
- [ ] CHK002 Are all five kinds of lock, and what each protects, covered by the rule? [Completeness, Spec §FR-002]
- [ ] CHK003 Is every change that is not checked listed by name? [Completeness, Spec §FR-005, §FR-006, §FR-007]
- [ ] CHK004 Does the spec say what stays unchanged after a refusal? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK005 Is it clear which song an edit is compared with? [Clarity, Spec §Clarifications]
- [ ] CHK006 Are the refusal codes and the content of the message specified exactly? [Clarity, Spec §FR-003]
- [ ] CHK007 Is "a step that changes locks and locked music together" separated from a step that sets a new lock and changes other music? [Clarity, Spec §FR-002]
- [ ] CHK008 Is it stated which settings of a locked track may change? [Clarity, Spec §FR-009]

## Requirement Consistency

- [ ] CHK009 Do both song forms follow one rule, with each remaining difference named? [Consistency, Spec §FR-002, §FR-009]
- [ ] CHK010 Is the order of the check and the tempo question free of contradiction with MG-2213? [Consistency, Spec §FR-008]
- [ ] CHK011 Is it clear which answer comes first when the piano roll refuses too? [Consistency, Spec §Assumptions]
- [ ] CHK012 Is undo in a passage treated the same way in every section of the spec? [Consistency, Spec §FR-001, §FR-005]

## Acceptance Criteria Quality

- [ ] CHK013 Can "every way to edit against every kind of lock" be counted? [Measurability, Spec §SC-001]
- [ ] CHK014 Does each planted fault name the test that must fail? [Measurability, Spec §SC-003]
- [ ] CHK015 Can "the same project file as before" be measured without the old build? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK016 Are requirements given for an approval that also sets or clears locks? [Coverage, Spec §FR-004]
- [ ] CHK017 Are locked bars that are only heard differently covered (tempo, metre, key, controllers)? [Coverage, Spec §Edge Cases]
- [ ] CHK018 Is the behaviour given when the stored region locks cannot be read? [Edge Case, Spec §Edge Cases]
- [ ] CHK019 Are two sections with one name covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK020 Is it stated how the person gets out: unlocking, going back, loading another song? [Coverage, Recovery, Spec §US3]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK021 Is the cost for songs without locks addressed? [Non-Functional, Plan §Technical Context]
- [ ] CHK022 Are the borders to MG-3928, 3932, 3934 and 3938 written down? [Dependency, Spec §Assumptions]
- [ ] CHK023 Are network, privacy and storage effects stated? [Non-Functional, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the state of these items and does not change them.
