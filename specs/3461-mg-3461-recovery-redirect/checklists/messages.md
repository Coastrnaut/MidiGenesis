# Requirements Quality Checklist: recovery text and network code check (MG-3461)

**Purpose**: Unit tests for the requirements of MG-3461 (wording, privacy, coverage check, planted failure)
**Created**: 2026-12-18
**Ownership**: `[x]` means the reviewer judged the requirement quality met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 - Does the spec state the content of the redirect cause (address tried to send elsewhere, request did not follow) and action (check the endpoint address)? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the set of codes needing entries defined, including the exclusion of allow decisions? [Completeness, Spec §FR-004, Edge Cases]
- [ ] CHK003 - Is the planted failure case defined with its code name and expected outcome? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK004 - Is "raised in src/qt" defined precisely enough to collect codes the same way every time? [Clarity, Assumptions]
- [ ] CHK005 - Are the wording rules (sentence count, length, forbidden characters) stated or referenced? [Clarity, Edge Cases]

## Requirement Consistency

- [ ] CHK006 - Is FR-006 (existing messages unchanged) consistent with the change of the recovery test's code count? [Consistency, Assumptions]
- [ ] CHK007 - Is the focus of network messages consistent with the catalogue's existing focus rule? [Consistency, Assumptions]

## Acceptance Criteria Quality

- [ ] CHK008 - Are SC-001..SC-003 measurable with counts (18 codes, 1 of 1 planted runs, 0 leaking messages)? [Measurability, Spec §SC]

## Non-Functional (Privacy)

- [ ] CHK009 - Does the spec forbid inserting key, payload, address or host into network messages? [Security, Spec §FR-003, Clarifications]
- [ ] CHK010 - Does the spec keep the refusal behaviour itself unchanged (no following of redirects)? [Security, Spec §US1]

## Dependencies & Assumptions

- [ ] CHK011 - Is it stated that no score, metric or chart number changes? [Assumption]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
