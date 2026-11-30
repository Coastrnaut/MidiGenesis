# Provider Pipeline Requirements Checklist: MG-482 Unified provider factory

**Purpose**: Unit tests for the requirements of the shared guarded provider pipeline (reviewer gate before implementation)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

Ownership: reviewer-owned. `[x]` means the lead judged the requirement-quality criterion satisfied, not that code is done. Clarifying questions were answered with defaults: standard depth, PR reviewer (lead), focus on bypass prevention plus safety layers.

## Requirement Completeness

- [x] CHK001 Are all outbound entry points enumerated with no "etc."? [Completeness, Spec §FR-008]
- [x] CHK002 Is every safety layer named, with its order, for every chain? [Completeness, Spec §FR-002]
- [x] CHK003 Is the MCP outbound question answered explicitly rather than left implicit? [Completeness, Spec §Edge Cases, Clarifications]
- [x] CHK004 Are the failure codes of the factory's own refusals listed? [Gap, data-model]
- [x] CHK005 Is the request/response validation layer defined, including which validation applies to requests and which to responses? [Clarity, Spec §FR-002]

## Bypass prevention and architecture test

- [x] CHK006 Is "construct directly" defined precisely enough to be checked mechanically (declaration, `new`, `make_*`, temporary)? [Clarity, Spec §FR-010]
- [x] CHK007 Are the allowed construction sites and the exempt test directories stated, with a rationale? [Completeness, Spec §Assumptions]
- [x] CHK008 Is "network object" defined with a concrete class list? [Clarity, Spec §Assumptions]
- [x] CHK009 Is a negative test (planted bypass) required, as well as the clean-tree pass? [Acceptance Criteria, Spec §SC-002]
- [x] CHK010 Is it specified how mocks prove that each entry point used the factory (observer record per entry point)? [Measurability, Spec §FR-009, SC-001]

## Consent, privacy, budget, audit

- [x] CHK011 Is the loopback no-consent behaviour stated as preserved and traced to MG-171? [Consistency, Spec §FR-004]
- [x] CHK012 Are both accepted consent sources (gate or embedded check) defined, and is the thread-safety reason documented? [Clarity, Clarifications Q4]
- [x] CHK013 Is the privacy-filter change on previously unfiltered paths called out as the only allowed behaviour difference? [Consistency, Spec §FR-011]
- [x] CHK014 Is the default budget defined so that no path gains automatic retries? [Clarity, Spec §FR-006]
- [x] CHK015 Is account failover limited to 401/403 with explicit non-triggers (429, spend limit, 529)? [Completeness, Spec §FR-005]
- [x] CHK016 Are audit records required to exclude secrets and prompt text, with overflow behaviour defined? [Coverage, Spec §FR-007, Edge Cases]

## Scenario and edge coverage

- [x] CHK017 Are negative scenarios (offline, no consent, revoked, invalid request, budget exhausted) each tied to "no request reaches an adapter"? [Coverage, Spec §SC-003]
- [x] CHK018 Is behaviour defined for a chain built on a worker thread versus the GUI thread? [Coverage, Spec §Edge Cases]
- [x] CHK019 Are malformed adapter configurations (both or neither) covered? [Edge Case, Spec §Edge Cases]

## Non-functional, invariants and evidence

- [x] CHK020 Is "no I/O during chain construction" stated as a requirement? [Spec §FR-012]
- [x] CHK021 Are lock/revision and durability invariants explicitly out of scope (no score mutation, no persistence) rather than silently omitted? [Gap, Assumption]
- [x] CHK022 Is keyboard/accessibility impact stated as none (no new UI), so its absence is intentional? [Gap]
- [x] CHK023 Is prior regression coverage named (which existing suites must stay green)? [Completeness, Spec §SC-004]
- [x] CHK024 Is the dependency divergence from MG-481 recorded, with the merge-before-end-to-end condition? [Traceability, Spec header]
- [x] CHK025 Is it stated that mocks and the loopback server never count as real model evidence? [Consistency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state and does not modify markers. Items stay unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; factory-only construction, consent/failover rules and profile/routing contracts cross-checked against the arch check and tests.
