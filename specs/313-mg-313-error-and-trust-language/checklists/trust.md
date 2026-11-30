# Trust Language Requirements Quality Checklist: MG-313

**Purpose**: Unit tests for the MG-313 requirements
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality satisfied; generated unchecked for the lead.

## Requirement Completeness

- [ ] CHK001 - Are save, network, task and cost state labels all enumerated? [Completeness, Spec §FR-001]
- [ ] CHK002 - Does the message catalog cover save failure, crash recovery, provider, consent, budget, uncertain dispatch, invalid response, stale proposal, lock conflict, cancel, offline, local endpoint and export failures? [Coverage, Spec §FR-002]
- [ ] CHK003 - Is a message defined for reopening a song with pending tasks that states nothing is sent until Resume? [Gap, Spec §FR-009]
- [ ] CHK004 - Is a message defined for late results that arrive after cancel? [Gap, Spec §FR-010]

## Requirement Clarity

- [ ] CHK005 - Are claim words and their justifying states listed explicitly? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is the negation rule for claims ("not saved") precise enough to avoid false failures? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is "what is safe" required to name a concrete revision or item rather than a generic reassurance? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK008 - Are save labels identical to MG-310 glossary and MG-312 status tokens? [Consistency, Spec §FR-001, §FR-006]
- [ ] CHK009 - Do task states match the glossary task statuses (queued, running, waiting for review, approved, failed, interrupted, uncertain)? [Consistency, Spec §FR-001]
- [ ] CHK010 - Are dialog vs banner placements consistent with the IA rule (dialogs only when blocking)? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK011 - Can every refusal rule be demonstrated with a seeded negative example? [Measurability, Spec §FR-007, §SC-003]

## Scenario and Edge Cases

- [ ] CHK012 - Are combined failures (save failure during a running request) specified? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 - Is local-endpoint privacy wording constrained (no claim that data stays on the computer)? [Coverage, Spec §FR-005]
- [ ] CHK014 - Is provider data retention wording constrained (no deletion promises)? [Coverage, Spec §FR-005]

## Non-Functional, Privacy, Evidence

- [ ] CHK015 - Do messages avoid exposing keys, e-mail addresses or file paths of the user profile? [Gap, Spec §FR-011]
- [ ] CHK016 - Is it explicit that wording was not tested with people? [Assumption, Spec §Assumptions]
- [ ] CHK017 - Is each rule traceable to a source or Round 3 decision? [Traceability, Spec §FR-008]

## Notes

- Gaps resolved by adding FR-009 (reopen with pending tasks), FR-010 (late result after cancel) and FR-011 (no keys, e-mail addresses or user-profile paths in message text; checker refuses `sk-ant`, `@` addresses and drive-letter user paths).
