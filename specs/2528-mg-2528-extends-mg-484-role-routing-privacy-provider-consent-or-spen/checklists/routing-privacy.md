# Routing Privacy Requirements Quality Checklist: MG-2528

**Purpose**: Unit tests for the requirements of the outbound summary, local-first suggestion, low local reasoning and kept prompt
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Is the exact list of request parts the summary names defined? [Completeness, Spec §Clarifications, §FR-001] — met: first clarification gives the fixed list
- [x] CHK002 - Is the call-log entry for a declined consent named? [Completeness, Spec §FR-002] — met: FR-002, class consent_declined
- [x] CHK003 - Are all next-step reason classes and their texts defined? [Completeness, Spec §Clarifications, §FR-007] — met: last clarification; one sentence per class
- [x] CHK004 - Is the behaviour for a standing grant (no prompt) defined for the summary? [Completeness, Spec §FR-012] — met: FR-012

## Requirement Clarity

- [x] CHK005 - Is "local failure" defined, including whether cancellation counts? [Clarity, Spec §FR-004] — met: FR-004 and the clarification on local failure (not cancelled, not declined)
- [x] CHK006 - Is "kept prompt" defined as the unchanged request with a digest, and who stores it? [Clarity, Spec §FR-007] — met: FR-007 and the clarification: the caller keeps it, nothing goes into the routing table
- [x] CHK007 - Is the scope of the low reasoning rule limited to local routes, with remote behaviour stated as unchanged? [Clarity, Spec §FR-006] — met: FR-006, last sentence; FR-013 for the studio's own local plan

## Requirement Consistency

- [x] CHK008 - Do FR-004/FR-005 and the no-silent-switch rule agree that a suggestion never changes the route? [Consistency] — met: FR-005 repeats that nothing switches or is sent
- [x] CHK009 - Are FR-007 and FR-008 consistent about which code gets a hint? [Consistency] — met: FR-007 only for an existing profile, FR-008 only for a missing one

## Acceptance Criteria Quality

- [x] CHK010 - Does each AC test (ac01..ac04) have a planted reversion that makes it fail? [Measurability, Spec §FR-011, Research §Planted faults] — met: FR-011, one reversion per test
- [x] CHK011 - Are success criteria stated as counts or equalities? [Measurability, Spec §SC-001..005] — met: percentages and zero counts

## Scenario and Edge Case Coverage

- [x] CHK012 - Are no-tools and over-cap tool lists covered? [Edge Case, Spec §Edge Cases] — met: first two edge cases
- [x] CHK013 - Is repeated local failure limited to one suggestion per role per session? [Edge Case, Spec §FR-004] — met: FR-004 and the third edge case
- [x] CHK014 - Is the case "no remote profile configured" covered? [Coverage, Spec §US2 AS3] — met: US2 scenario 3
- [x] CHK015 - Is an unknown availability reason covered? [Edge Case, Spec §Edge Cases] — met: last edge case

## Non-Functional Requirements

- [x] CHK016 - Is it explicit that the summary and hint contain no prompt, response, key, credential or path? [Security, Spec §FR-003] — met: FR-003 for the summary; the last clarification for the hint
- [x] CHK017 - Are mock-only tests and "mocks never real models" stated? [Constraint, Spec §FR-010] — met: FR-010
- [x] CHK018 - Is consent before the first remote send stated with zero sends on decline? [Security, Spec §FR-002, §SC-001] — met: FR-002 and SC-001

## Dependencies and Assumptions

- [x] CHK019 - Is back-compat of stored routing tables and dispatch records defined? [Coverage, Spec §FR-009] — met: FR-009
- [x] CHK020 - Is the consent dialog widget marked as a studio-window split? [Assumption, Spec §Assumptions, §Notes] — met the other way round: Assumptions now say that no widget change and no split is needed, because the dialog shows the request's own text
- [x] CHK021 - Is "no metric registry row or CHART change" stated? [Assumption, Spec §Assumptions] — met: last assumption

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
