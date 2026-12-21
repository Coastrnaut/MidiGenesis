# UX and Privacy Requirements Checklist: Local request status states

**Purpose**: Unit tests for the requirements of MG-2299 (status wording, state distinction, remote behaviour, no-resend
and no-switch, privacy of texts, testability)
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are status texts specified for each of the three states (unavailable, slow, cancelled)? [Completeness, Spec §FR-001..003]
- [x] CHK002 - Are announcement contents specified for each state, including the no-resend/no-switch sentence? [Completeness, Spec §FR-004]
- [x] CHK003 - Is the announcement level (assertive or polite) specified per state? [Gap]
- [x] CHK004 - Is it specified whether Retry is offered for the cancelled mark? [Gap]
- [x] CHK005 - Is the status text defined when the cancelled mark is set but no model id is known? [Completeness, Contract]

## Requirement Clarity

- [x] CHK006 - Is "local provider" defined unambiguously (loopback local-model kind only)? [Clarity, Clarifications]
- [x] CHK007 - Are the stable state ids named exactly (`local_unavailable`, `local_slow`, `cancelled`)? [Clarity, Spec §FR-008]
- [x] CHK008 - Is it clear which events clear the cancelled mark? [Clarity, Spec §FR-003, Data Model]

## Requirement Consistency

- [x] CHK009 - Do the status texts in the spec, data model and contract match word for word? [Consistency]
- [x] CHK010 - Is the remote-provider behaviour in FR-005 consistent with User Story 2 and the clarifications? [Consistency]
- [x] CHK011 - Is the offline-choice edge case consistent with the MG-590 rule that failures are ignored while offline? [Consistency, Edge Cases]

## Acceptance Criteria Quality

- [x] CHK012 - Is the planted failure (restored MG-062 mapping) for `backlog.r8_026.ac01` stated so it can be checked objectively? [Measurability, Spec §SC-002]
- [x] CHK013 - Is "byte-identical" for remote texts verifiable by named existing tests? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are repeated identical failures (same state twice) addressed (one announcement, not two)? [Edge Case, Gap]
- [x] CHK015 - Are transitions between different local failure states addressed? [Edge Case, Spec Edge Cases]
- [x] CHK016 - Is a cancel while not connected addressed? [Edge Case, Spec Edge Cases]

## Non-Functional (privacy, accessibility, safety)

- [x] CHK017 - Is it required that status and announcement texts carry no prompt, key or provider message text? [Privacy, Spec §FR-004]
- [x] CHK018 - Is it required that the state is conveyed in text, not colour alone? [Accessibility, Spec §US1-4]
- [x] CHK019 - Are no-resend and no-provider-switch invariants required for every new transition? [Safety, Spec §FR-006, §SC-004]
- [x] CHK020 - Is the Qt-free placement of the rule stated? [Constraint, Spec §FR-007]

## Dependencies and Assumptions

- [x] CHK021 - Is the reliance on MG-062's existing time limit and failure kinds documented? [Assumption]
- [x] CHK022 - Is it stated that tests use planted failures only and contact no server? [Assumption]

## Notes

- Reviewed by the feature agent on 2026-12-20 at the lead's request; see the commit for the spec changes made.
