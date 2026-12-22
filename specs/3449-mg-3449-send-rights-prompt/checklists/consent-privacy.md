# Consent and Privacy Requirements Checklist: MG-3449 send rights prompt

**Purpose**: Validate that the consent, privacy and refusal requirements are complete, clear and testable before tasks
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is "imported or third-party material" defined by an observable marker rather than a judgement? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the verbs that carry song material, and the one that does not, named? [Completeness, Spec §FR-001]
- [x] CHK003 - Are the fields of the confirmation record listed, with what it must never hold? [Completeness, Spec §FR-004]
- [x] CHK004 - Is the location of the record defined per route? [Completeness, contracts/send-rights.md]
- [x] CHK005 - Is the behaviour defined when the record cannot be written? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK006 - Is "no silent default" made concrete (the default answer, what closing the question means)? [Clarity, Spec §FR-002]
- [x] CHK007 - Is it stated how long one confirmation is valid (one request, by text hash)? [Clarity, Spec §Clarifications]
- [x] CHK008 - Are the three refusal codes named with the condition for each? [Clarity, contracts/send-rights.md]
- [x] CHK009 - Is the question's wording (what it names and asks) specified? [Clarity, contracts/send-rights.md]

## Requirement Consistency

- [x] CHK010 - Is the order of the rights question and the cloud consent question the same in the clarifications, user stories and edge cases? [Consistency, Spec §Clarifications]
- [x] CHK011 - Is the time the record is written consistent between FR-004, the clarifications and the edge cases for both routes? [Consistency, Spec §FR-004]
- [x] CHK012 - Is the separation from cloud consent stated without contradiction (answers and records kept apart)? [Consistency, Spec §FR-003]

## Acceptance Criteria Quality

- [x] CHK013 - Is each success criterion countable (calls, records, changed goldens)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK014 - Does a success criterion require that removing the check makes a named test fail? [Measurability, Spec §SC-004]

## Scenario Coverage

- [x] CHK015 - Are Yes, No and closing covered with Given/When/Then for every story? [Coverage, Spec §User Stories]
- [x] CHK016 - Is a request with a confirmation for a different request covered? [Coverage, Spec §User Story 3]
- [x] CHK017 - Are edited imports and imports marked owned-shareable addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK018 - Are stopped or busy routes addressed (no question for a send that cannot happen)? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK019 - Is "no automatic resend" and "no switch to another route or offline" stated? [Non-Functional, Spec §FR-008]
- [x] CHK020 - Is byte identity for own songs stated for request text, call records and consent records? [Non-Functional, Spec §FR-009]
- [x] CHK021 - Are keyboard route, escape behaviour, accessible name and the no-new-Alt-shortcut rule stated? [Accessibility, Spec §FR-010]
- [x] CHK022 - Is it stated that tests use mock providers only, with no network? [Non-Functional, Spec §Assumptions]

## Dependencies & Assumptions

- [x] CHK023 - Is the dependency on the existing import marker (MG-1060, MG-3545) named? [Dependency, research.md R1]
- [x] CHK024 - Are the out-of-scope paths (factory batch, per-track third-party marks) stated with a reason? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
- Review 2026-12-21 (slot 1): every item evaluated against spec, plan and contract. Fixed before ticking: CHK018 (the
  edge case now separates a busy panel, no question, from a stopped route, which refuses after the question with
  nothing sent and no record).
