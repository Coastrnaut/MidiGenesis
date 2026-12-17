# Safety Requirements Quality Checklist: Claude API route for Create (MG-3655)

**Purpose**: Unit tests for the requirements of the API route's safety rules (consent, no resend, no silent switch, key
pinning, uncertain record, pooling, record privacy, mock labelling)
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Are the steps that must precede every send listed with their order? [Completeness, Spec §FR-003]
- [x] CHK002 Is the per-song consent's content (model, cap, key label) and when it is asked again specified? [Completeness, Spec §FR-003, US1]
- [x] CHK003 Is it specified that the key itself is never written and which label is recorded? [Completeness, Spec §FR-005]
- [x] CHK004 Are all fields of the call record, and the fields it must never hold, listed? [Completeness, Spec §FR-008]
- [x] CHK005 Is the behaviour for a second send while one is running specified? [Gap]
- [x] CHK006 Is the behaviour defined when the closing line of a call record cannot be written? [Gap, Exception Flow]

## Requirement Clarity

- [x] CHK007 Is "spend refusal" defined precisely enough to tell it from a rate limit or a local budget limit? [Clarity, Spec §FR-006]
- [x] CHK008 Is the length of a "route session" (when the stop ends) defined? [Clarity, Clarifications, Spec §FR-006]
- [x] CHK009 Is the worst-case estimate defined with a formula? [Clarity, Clarifications]
- [x] CHK010 Is the arm label's format defined? [Clarity, Key Entities]

## Requirement Consistency

- [x] CHK011 Do the refusal codes in the spec match the contract table? [Consistency, contracts/api-route-contract.md]
- [x] CHK012 Are "no switch to the CLI, another provider or offline" statements consistent between FR-006, FR-007 and US2? [Consistency]
- [x] CHK013 Is the journal settlement for a cancelled call consistent between US3 and the clarification? [Consistency]

## Acceptance Criteria Quality

- [x] CHK014 Is every refusal case tied to a measurable "zero requests reach the provider" outcome? [Measurability, Spec §SC-002]
- [x] CHK015 Is the crash case measurable (open records and resends counted)? [Measurability, Spec §SC-004]

## Scenario Coverage

- [x] CHK016 Are primary (confirmed Create), alternate (no consent, other model or cap), exception (budget, unpriced, failure, spend refusal) and recovery (crash) flows all specified? [Coverage]
- [x] CHK017 Is a rate-limited (429) answer's effect on the route (stop or not, resend or not) specified? [Gap, Exception Flow]

## Edge Case Coverage

- [x] CHK018 Are missing key, missing cap, unpriced model and unwritable records covered? [Edge Case, Spec §Edge Cases]
- [x] CHK019 Is the case of a chosen but unavailable Claude Code beside a connected API addressed (no fall to the API)? [Edge Case, Gap]

## Non-Functional Requirements

- [x] CHK020 Is the zero-outbound-connection rule for tests stated? [Security, Spec §FR-013, SC-006]
- [x] CHK021 Is the location of records, consent and journal, and their exclusion from the portable archive, specified? [Privacy, Spec §FR-012]
- [x] CHK022 Is the mock labelling of records and the label stated so a mock never counts as a real model? [Honesty, Spec §FR-011, Edge Cases]

## Dependencies & Assumptions

- [x] CHK023 Is the divergence from the unbuilt MG-3654 sheet recorded with how it is replaced later? [Dependency, Background]
- [x] CHK024 Is the assumption that the studio connection uses one stored key stated, with what happens for a key ring? [Assumption, Spec §Assumptions]

## Notes

- Review 2026-12-17 (autonomous): CHK005, CHK006, CHK007, CHK017 and CHK019 were gaps; FR-014..FR-017 and four edge
  cases were added; CHK011 needed `route.api.busy` in the contract. All 24 items now met.
