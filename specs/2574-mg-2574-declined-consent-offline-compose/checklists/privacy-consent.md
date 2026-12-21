# Privacy and Consent Requirements Checklist: Declined consent suggests offline compose

**Purpose**: Unit tests for the requirements of MG-2574 (decline path, no contact, announcement texts, no stored refusal,
offline plan, testability)
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the fallback reason id and its fixed message and retry hint specified? [Completeness, Spec §FR-001, Data Model]
- [x] CHK002 - Is the unavailable reason returned by the route on decline specified, including the offline suggestion? [Completeness, Spec §FR-002, Contract]
- [x] CHK003 - Is the policy outcome specified for every starting mode (Offered, Accepted, Connected, Fallback, Offline)? [Completeness, Spec §US2]
- [x] CHK004 - Is the offline plan's provenance (source and fallback reason) specified? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK005 - Is "offer shown" defined in a checkable way? [Clarity, Assumptions]
- [x] CHK006 - Is "offline status" defined in a checkable way? [Clarity, Clarifications]
- [x] CHK007 - Is the difference from the existing `declined` and `consent_revoked` reasons stated? [Clarity, Research]

## Requirement Consistency

- [x] CHK008 - Is FR-005 (decline not stored) consistent with the edge case that AI asks again? [Consistency]
- [x] CHK009 - Is the split of AC-2 and AC-3 stated consistently in the input, scope and assumptions? [Consistency]

## Acceptance Criteria Quality

- [x] CHK010 - Are the zero counters (requests, chains, grants) and the single announcement measurable? [Measurability, Spec §SC-001]
- [x] CHK011 - Is the planted failure (restored MG-585 behaviour) for the backlog test stated? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK012 - Is a closed (not answered) consent dialog addressed? [Edge Case]
- [x] CHK013 - Is a provider that needs no consent excluded explicitly? [Edge Case]
- [x] CHK014 - Is a repeated decline (no second announcement) addressed? [Edge Case, Spec §US2-2]

## Non-Functional (privacy, safety)

- [x] CHK015 - Is it required that announcements carry no key, prompt or provider message text? [Privacy, Spec §FR-006]
- [x] CHK016 - Are no-resend and no-switch required after a decline? [Safety, Spec §FR-004]
- [x] CHK017 - Is the Qt-free placement of the policy rule stated? [Constraint, Spec §FR-007]

## Dependencies and Assumptions

- [x] CHK018 - Is the reuse of the MG-585 song-flow fallback and Continue offline stated as a dependency? [Dependency, Spec §FR-003]
- [x] CHK019 - Is it stated that tests use planted prompts and mocks only? [Assumption]

## Notes

- Reviewed by the feature agent on 2026-12-20 at the lead's request.
