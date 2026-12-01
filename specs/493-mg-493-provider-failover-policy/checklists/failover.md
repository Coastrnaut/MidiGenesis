# Failover policy requirements quality checklist: MG-493

**Purpose**: Reviewer-owned unit tests for the MG-493 requirements (no automatic retry/fallback/account switch, authorization, accounting, restart, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is complete. `/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [x] CHK001 - Is every provider failure kind mapped to exactly one action (key failover, pause, fail)? [Completeness, Spec §FR-001]
- [x] CHK002 - Are all pause choices and what each stores enumerated, with account switching explicitly absent? [Completeness, Spec §FR-004, Clarifications]
- [x] CHK003 - Are the stored fields of a pause and of a resolution defined? [Completeness, Key Entities, data-model]

## Requirement Clarity

- [x] CHK004 - Is "spend limit" defined across its provider forms (402, spend-cap 429, user-limit 400)? [Clarity, Edge Cases, research R1]
- [x] CHK005 - Is "authorized" defined as a user actor, with agents and the system excluded? [Clarity, Spec §FR-005]
- [x] CHK006 - Is the consent confirmation for switch-provider defined (who checks it and what is recorded)? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK007 - Is the existing 401/403 key-file failover described as unchanged, consistent with MG-482's chain order? [Consistency, Spec US3]
- [x] CHK008 - Do the pause rules agree with the MG-176/MG-177 retry behaviour once the policy layer is present (no automatic retry)? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [x] CHK009 - Are SC-001..SC-004 stated as exact counts (requests reaching providers, pending pauses, new attempts, refusals)? [Measurability, Spec SC]

## Scenario and Edge Case Coverage

- [x] CHK010 - Are pauses without a workspace budget binding covered? [Edge Case, Clarifications]
- [x] CHK011 - Is wait-and-retry with an exhausted budget covered (refused, pause stays)? [Edge Case, Spec US2-1]
- [x] CHK012 - Is repeated resolution covered? [Edge Case, Spec US2-4]

## Non-Functional: human control, network, durability

- [x] CHK013 - Is it explicit that nothing in the feature sends on its own, including on reopen? [Human control, Spec §FR-008, US1-3]
- [x] CHK014 - Is durability of pending pauses across restart required and measurable? [Durability, Spec SC-002]
- [x] CHK015 - Are payloads of stored pauses restricted to codes, ids and fixed text (no prompts or keys)? [Privacy, data-model]

## Dependencies and Evidence

- [x] CHK016 - Are dependencies on MG-485 (ledger), MG-486 (consent) and the key-file failover documented? [Dependency, Design basis]
- [x] CHK017 - Is it stated that provider behaviour is modelled with mock adapters and vendor documentation, not real calls? [Assumption, quickstart]

## Notes

- Generated for reviewer use; left unchecked by the agent.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; transactional reservation, append-only audit, DPAPI ciphertext-only transcripts, port-only dialog and pause-not-switch failover cross-checked against tests.
