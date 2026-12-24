# Privacy and Storage Requirements Checklist: A denied answer is never kept

**Purpose**: Unit tests for the requirements of MG-4612
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means an outside reader judged the requirement text good enough. The writer left every box open.

## Requirement Completeness

- [ ] CHK001 - Are all seven denial codes (six response codes and the tool-call shape failure) named as "denied answer"? [Completeness, Spec §Words]
- [ ] CHK002 - Are both kept copies (chain audit transcript and song transcript) covered by a requirement? [Coverage, Spec §FR-002]
- [ ] CHK003 - Is what the record still keeps for a denial listed field by field? [Completeness, Spec §FR-003]
- [ ] CHK004 - Is the guide paragraph change stated with the sentence that must stay? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK005 - Is "transcripts on" defined for both kept copies? [Clarity, Spec §Words]
- [ ] CHK006 - Is the new layer position stated exactly (inside both record layers, above the rest)? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK007 - Do the facts explain why a layer swap alone is not enough, and do the requirements cover the part-text path? [Consistency, Spec §Facts, §FR-002]
- [ ] CHK008 - Are real partial answers (cut streams, resilience stops) kept unchanged, consistent with MG-4260? [Consistency, Spec §FR-004]
- [ ] CHK009 - Does the rule that budget still books a denied call's usage agree with the new order? [Consistency, Spec §Edge Cases]

## Scenario Coverage

- [ ] CHK010 - Are transcripts-off, clean-answer and pre-send refusal cases covered? [Coverage, Spec §User Story 1]
- [ ] CHK011 - Is a denied tool call's arguments case covered? [Edge Case, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK012 - Can SC-001 be measured per denial code from the kept records alone? [Measurability, Spec §SC-001]
- [ ] CHK013 - Is each planted fault tied to one named test? [Measurability, Spec §SC-003]

## Dependencies and Scope

- [ ] CHK014 - Is the owner's other choice named and marked as not taken? [Scope, Spec §Input, §Assumptions]
- [ ] CHK015 - Are the tests that pin the layer order named so they change in the same commit? [Dependency, Spec §FR-005]

## Notes

- `/speckit-implement` reads these boxes; it does not change them.
