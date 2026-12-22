# Paid Answers Checklist: A paid answer is judged by the song's own tuning

**Purpose**: Review the requirements about judging, naming and keeping paid answers before implementation
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[X]` means the requirement text was reviewed and is good enough to build from. It says nothing about the code.

## Requirement Completeness

- [ ] CHK001 Are all routes that judge an answer listed? [Completeness, Spec §FR-004]
- [ ] CHK002 Is it specified which part of a refused answer is stored and which is not? [Completeness, Spec §FR-007, §FR-014]
- [ ] CHK003 Is the behaviour specified when the store refuses the record? [Completeness, Spec §FR-010]
- [ ] CHK004 Are the parts of a reason in words listed? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK005 Is "never stricter" defined so that each pitch can be decided? [Clarity, Spec §FR-002]
- [ ] CHK006 Is the moment of storing fixed relative to showing and to the next request? [Clarity, Spec §FR-007]
- [ ] CHK007 Is it clear which refused answers count as paid, and what happens to offline ones? [Clarity, Spec Edge Cases]
- [ ] CHK008 Are the numbers of shown and stored reasons, rows and notes given? [Clarity, Spec Edge Cases]

## Requirement Consistency

- [ ] CHK009 Do FR-001 and FR-013 fit together, a new range for answers and no other notes when building? [Consistency]
- [ ] CHK010 Does FR-007 agree with the rule that Approvals holds only what can be approved? [Consistency, Spec Clarifications]
- [ ] CHK011 Does FR-010 agree with going on after a refusal (US3/2)? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK012 Can SC-001 fail today, and does SC-002 say which fault must be found? [Measurability]
- [ ] CHK013 Do SC-003 and SC-004 cover all programs and pitches instead of examples? [Measurability]

## Scenario and Edge Case Coverage

- [ ] CHK014 Are drums, unknown programs and picked bass covered? [Coverage, Spec Edge Cases]
- [ ] CHK015 Is an answer that cannot be read covered, with what the person sees? [Coverage, Spec Edge Cases]
- [ ] CHK016 Is reopening the song covered, including that nothing is sent? [Coverage, Spec §US3/3, §FR-009]
- [ ] CHK017 Are older songs without the record covered? [Coverage, Spec §US3/5]

## Privacy

- [ ] CHK018 Is it stated that the model's words, keys and addresses are not stored? [Privacy, Spec §FR-014]
- [ ] CHK019 Is it stated whether the record leaves with a backup or an archive? [Privacy, Spec Assumptions]

## Dependencies and Assumptions

- [ ] CHK020 Is it said which routes a person can reach today and how the others are proved? [Assumption, Spec Assumptions]
- [ ] CHK021 Are the things left out named (range in the request, applying a refused answer)? [Scope, Spec Assumptions]
- [ ] CHK022 Is the record's field list in the plan consistent with the spec's entity? [Consistency, data-model.md]

## Notes
