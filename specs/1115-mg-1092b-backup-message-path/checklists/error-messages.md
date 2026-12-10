# Error Message Requirements Checklist: Project save backup refusal names the file (MG-1092b)

**Purpose**: Unit tests for the requirements of the save refusal message change (content, unchanged neighbours, proof, fault map, privacy)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Is the exact new message text, including quoting and punctuation, written down? [Completeness, Spec §FR-001]
- [x] CHK002 Is it stated which path string appears (the caller's argument, not a normalized or temporary path)? [Completeness, Spec §FR-001]
- [x] CHK003 Are the unchanged refusals (codes and messages) listed explicitly rather than implied? [Completeness, Spec §FR-003, contracts/save-refusal-messages.md]
- [x] CHK004 Is the evidence the feature produces named (closure record and targeted test log)? [Completeness, Spec §FR-006, Plan]
- [x] CHK005 Are the fault map row's final column values all defined (tests, status, reason, review)? [Completeness, Spec §FR-005, data-model.md]

## Requirement Clarity

- [x] CHK006 Is "names the path" defined as a checkable property (the message contains the target path string)? [Clarity, Spec §SC-001]
- [x] CHK007 Is "project save" scoped to a named set of callers or to the shared text save they all use? [Clarity, Spec §Assumptions]
- [x] CHK008 Is the removal of the test's special case stated so the reviewer can tell an assertion from a printed note? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK009 Is the message form consistent with the other path-bearing refusal of the same save (`io.open`)? [Consistency, Spec §FR-001, research.md R1]
- [x] CHK010 Do the clarification answers, FR-003 and the contract agree that only `io.backup` changes? [Consistency, Spec §Clarifications]
- [x] CHK011 Is the closure record location consistent between the clarifications, FR-006 and the plan? [Consistency]

## Acceptance Criteria Quality

- [x] CHK012 Are the success criteria countable (4 of 4 cases, 0 FINDING lines, 0 gap rows in the area)? [Measurability, Spec §SC-001..SC-003]
- [x] CHK013 Does each user-story scenario use Given/When/Then with an observable outcome? [Acceptance Criteria, Spec §User Story 1]
- [x] CHK014 Is it required that the new assertion is shown to fail on the old message before the fix (test-first)? [Measurability, Plan §Design steps]

## Scenario and Edge Case Coverage

- [x] CHK015 Are non-ASCII paths addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK016 Is the state after the refusal (original unchanged, no temporary file) required, not only the text? [Coverage, Spec §FR-002]
- [x] CHK017 Is a successful save required to stay byte-identical? [Coverage, Spec §FR-003, Edge Cases]

## Non-Functional (Privacy and Platform)

- [x] CHK018 Is the decision to show the full path unredacted justified against the privacy rules (who sees it, no logging or telemetry change)? [Privacy, Spec §Assumptions, Clarifications]
- [x] CHK019 Is the Qt-free core constraint stated for the changed code? [Constraint, Spec §Assumptions]
- [x] CHK020 Are no-new-code and no-new-diagnostic constraints stated? [Constraint, Spec §FR-001, Plan §Technical Context]

## Dependencies and Assumptions

- [x] CHK021 Is the dependency on MG-1092 (finding, fault map row, test) cited with paths? [Traceability, Spec §Input]
- [x] CHK022 Is the branch-only ledger rule for Round 8 recorded? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
