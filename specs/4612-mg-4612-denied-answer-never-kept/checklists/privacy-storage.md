# Privacy and Storage Requirements Checklist: A denied answer is never kept

**Purpose**: Unit tests for the requirements of MG-4612
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means an outside reader judged the requirement text good enough. The writer left every box open.

## Requirement Completeness

- [x] CHK001 - Are all seven denial codes (six response codes and the tool-call shape failure) named as "denied answer"? [Completeness, Spec §Words] (reader T1R, 2026-12-24: right; the six match the guide table, ai-composer.md:1238-1244, and provider.malformed is provider_factory.cpp:38)
- [x] CHK002 - Are both kept copies (chain audit transcript and song transcript) covered by a requirement? [Coverage, Spec §FR-002] (reader T1R, 2026-12-24: right; both go through keptTranscript, audit.cpp:615 and mainwindow.cpp:320)
- [x] CHK003 - Is what the record still keeps for a denial listed field by field? [Completeness, Spec §FR-003] (reader T1R, 2026-12-24: right; FR-003 and the Clarification match the fields validation copies, provider_factory.cpp:42-48)
- [x] CHK004 - Is the guide paragraph change stated with the sentence that must stay? [Completeness, Spec §FR-006] (reader T1R, 2026-12-24: right; the sentence is at ai-composer.md:1246)

## Requirement Clarity

- [x] CHK005 - Is "transcripts on" defined for both kept copies? [Clarity, Spec §Words] (reader T1R, 2026-12-24: right; the chain option, provider_factory.cpp:500 `o.auditTranscript`, and the song's setting)
- [x] CHK006 - Is the new layer position stated exactly (inside both record layers, above the rest)? [Clarity, Spec §Clarifications] (reader T1R, 2026-12-24: right; the plan's list agrees)

## Requirement Consistency

- [x] CHK007 - Do the facts explain why a layer swap alone is not enough, and do the requirements cover the part-text path? [Consistency, Spec §Facts, §FR-002] (reader T1R, 2026-12-24: right; refusedText at provider_factory.cpp:50 and audit.cpp:461)
- [x] CHK008 - Are real partial answers (cut streams, resilience stops) kept unchanged, consistent with MG-4260? [Consistency, Spec §FR-004] (reader T1R, 2026-12-24: right; stream.cpp:253, :258 and resilience.cpp:180, MG-4260 FR-033)
- [x] CHK009 - Does the rule that budget still books a denied call's usage agree with the new order? [Consistency, Spec §Edge Cases] (reader T1R, 2026-12-24: right; budget layers are pushed at :415 and :453, below validation in both orders)

## Scenario Coverage

- [x] CHK010 - Are transcripts-off, clean-answer and pre-send refusal cases covered? [Coverage, Spec §User Story 1] (reader T1R, 2026-12-24: right, after the fix: "the record is as today" for a pre-send refusal could not hold once the records sit outside validation; the edge case and FR-008 now say what is recorded)
- [x] CHK011 - Is a denied tool call's arguments case covered? [Edge Case, Spec §Edge Cases] (reader T1R, 2026-12-24: right; FR-002)

## Acceptance Criteria Quality

- [x] CHK012 - Can SC-001 be measured per denial code from the kept records alone? [Measurability, Spec §SC-001] (reader T1R, 2026-12-24: right; each record carries its failureCode, audit.cpp:606)
- [x] CHK013 - Is each planted fault tied to one named test? [Measurability, Spec §SC-003] (reader T1R, 2026-12-24: right, after the fix: the old-order plant also turns the layer-order tests red; SC-003 now names which tests each plant turns red and the logs)

## Dependencies and Scope

- [x] CHK014 - Is the owner's other choice named and marked as not taken? [Scope, Spec §Input, §Assumptions] (reader T1R, 2026-12-24: right)
- [x] CHK015 - Are the tests that pin the layer order named so they change in the same commit? [Dependency, Spec §FR-005] (reader T1R, 2026-12-24: right; named in Facts and SC-003)

## Notes

- `/speckit-implement` reads these boxes; it does not change them.
