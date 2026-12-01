# Provider Integration Gate Requirements Checklist: MG-496

**Purpose**: Requirements-quality review of the gate before and during implementation
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/provider-gate.md](../contracts/provider-gate.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer judged the requirement quality sufficient; it does not mean
the implementation is done. Generated unchecked for the lead.

## Requirement Completeness

- [ ] CHK001 - Is every durable record kind that must survive reopen enumerated (proposals, candidates, audit, ledger, journal, pauses, assignments, loop records)? [Completeness, Spec §FR-004]
- [ ] CHK002 - Are all scenarios named in the scope (offline, Claude, Qwen, revoke, switch, tool loops, real smoke) mapped to a gate slot? [Completeness, Contract]
- [ ] CHK003 - Are the refusal outcomes (consent, budget, unknown tool, lock, bounds) each specified with what must not happen afterwards? [Completeness, Spec §US2]
- [ ] CHK004 - Is the grant check defined (offered tools per role; roles without the propose grant)? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK005 - Is "network count" defined by a concrete measurement and an expected value? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is "actual vs model evidence" defined as separate report fields with mock labels? [Clarity, Spec §FR-005]
- [ ] CHK007 - Is "identical after reopen" defined (what is compared, byte for byte)? [Clarity, Data model]
- [ ] CHK008 - Are the per-turn and per-loop bounds stated as numbers the gate uses? [Clarity, Spec §US2-4]

## Requirement Consistency

- [ ] CHK009 - Is the switch scenario consistent with MG-493 (person-only, consent confirmation) and MG-494 (unknown outcomes first)? [Consistency, Spec §US1-4]
- [ ] CHK010 - Are budget refusals consistent with the MG-485 ledger (refused before the adapter, not charged)? [Consistency, Spec §US2-6]
- [ ] CHK011 - Does the staged-proposal requirement agree with MG-361 (draft branch, main unchanged)? [Consistency, Spec §SC-004]

## Acceptance Criteria Quality

- [ ] CHK012 - Are SC-001..SC-005 each objectively checkable by the gate run alone? [Measurability, Spec §SC]
- [ ] CHK013 - Is the real smoke excluded from pass/fail and recorded as owner-pending? [Measurability, Spec §US3-2]

## Scenario Coverage

- [ ] CHK014 - Are exception flows covered for both providers (Claude-like and Qwen-like) in tool loops? [Coverage, Spec §US2]
- [ ] CHK015 - Is recovery covered (reopen, read-only second instance)? [Coverage, Spec §Edge Cases]

## Edge Case Coverage

- [ ] CHK016 - Are revocation before the first request, between turns and a switch without consent addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 - Is a stale proposal (base changed) addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK018 - Is "no unintended network" stated for the whole gate including setup? [Security, Spec §FR-001]
- [ ] CHK019 - Are privacy limits stated (no prompt text in audit rows; consent settings isolated from the user's)? [Privacy, Gap]
- [ ] CHK020 - Is regression of existing provider tests required? [Regression, Spec §FR-007]
- [ ] CHK021 - Is keyboard access explicitly out of scope (no UI)? [Accessibility, Spec §Non-goals]

## Dependencies & Assumptions

- [ ] CHK022 - Is the MG-495 ordering dependency addressed (gate does not depend on its notice text)? [Dependency, Spec §Assumptions]
- [ ] CHK023 - Is the owner blocker for the real smoke recorded with what approval is needed? [Assumption, Spec §Clarifications]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
