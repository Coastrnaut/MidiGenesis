# Privacy and No-Dispatch Requirements Quality Checklist: Revise a failed proposal

**Purpose**: Unit tests for the requirements of MG-1297 (no send, consent, no resend, original unchanged, refusals)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is "failed proposal" defined by named states? [Completeness, Spec §Assumptions, FR-001]
- [x] CHK002 - Are the fields copied into the new request listed exhaustively, and the one changed field named? [Completeness, Spec §US1-1, FR-002]
- [x] CHK003 - Is the link from the new request to the revised one specified, including how older records read? [Completeness, Spec §FR-006]
- [x] CHK004 - Is every refusal (state, unknown id, agent caller, read-only, invalid text) specified with "nothing written"? [Coverage, Spec §FR-005, Edge Cases]

## Privacy, Consent and No-Resend

- [x] CHK005 - Is it stated that revising adds no dispatch, provider call or budget reservation? [Spec §FR-004]
- [x] CHK006 - Is the consent route for a later send of the revised request stated? [Consent, Spec §FR-004]
- [x] CHK007 - Is it stated why uncertain (dispatched, no outcome) requests are excluded, consistent with the no-resend rule? [Consistency, Gap]
- [x] CHK008 - Is the independent counter defined so it does not read the feature's own dispatch view? [Clarity, Spec §Clarifications, SC-001]
- [x] CHK009 - Is it stated that the mock provider never counts as a real model? [Constitution, Spec §Clarifications]

## Unchanged Original

- [x] CHK010 - Is "original revision unchanged" scoped (request records, candidate, branch heads, no new song version)? [Clarity, Spec §US1-2, SC-002, Assumptions]

## Scenario Coverage and Measurability

- [x] CHK011 - Is the planted dispatching revise path described with its expected counts? [Coverage, Spec §US2, SC-003]
- [x] CHK012 - Is the offline refused case covered (edit kept, saved not applied)? [Coverage, Spec §US1-4]
- [x] CHK013 - Is revising the same failed request twice specified? [Edge Case, Spec §Edge Cases]

## Notes

- CHK007 gap fixed: Edge Cases now explain why uncertain requests are never revised (no-resend). 13/13 met.
- Reviewed by the feature agent right after generation (lead brief).
