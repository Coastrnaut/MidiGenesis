# Resume/Retry Routing Requirements Checklist: MG-494

**Purpose**: Requirements-quality review (unit tests for the written requirements) before and during implementation
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/resume-routing.md](../contracts/resume-routing.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer judged the requirement quality sufficient; it does not mean
the implementation is done. Generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Is every crash point at which a paid call can be lost or duplicated (before dispatch mark, after mark before send, after send before answer record, after answer before tool, after tool before result) enumerated? [Completeness, Spec §US1, §US2]
- [x] CHK002 - Are the choices offered for each unresolved state (never sent, unknown, response incomplete, unknown loop turn, pause) specified? [Completeness, Spec §FR-001]
- [x] CHK003 - Is the behaviour for a started tool without a saved result defined for both repeat-safe and state-changing tools? [Completeness, Spec §FR-006]
- [x] CHK004 - Are the records written by a durable loop and their order specified? [Completeness, Data model]
- [x] CHK005 - Is what a budget renewal copies (limits, role budgets) and keeps (old spending) specified? [Completeness, Spec §FR-010]
- [x] CHK006 - Are the conditions under which a provider switch is refused complete (agent, same profile, no consent, unresolved request or turn, non-reassignable task state)? [Completeness, Spec §FR-009]

## Requirement Clarity

- [x] CHK007 - Is "no duplicate paid calls" defined measurably (calls after resume = explicitly authorized calls)? [Clarity, Spec §SC-001]
- [x] CHK008 - Is "model nondeterminism acknowledged" defined as an observable marking in result and record? [Clarity, Spec §FR-008]
- [x] CHK009 - Is "last durable tool result" unambiguous with respect to partially recorded turns? [Clarity, Spec §US2]
- [x] CHK010 - Is "charged exactly once across both views" defined with the three totals that must agree? [Clarity, Spec §SC-003]

## Requirement Consistency

- [x] CHK011 - Are the acknowledgement rules for loop turns consistent with the MG-341 rules for journal requests (billable vs non-billable)? [Consistency, Spec §FR-003]
- [x] CHK012 - Is the crash-between-reservation-and-intent edge case consistent with the MG-485 conservative recovery rule? [Consistency, Spec §Edge Cases]
- [x] CHK013 - Is the retry-owner requirement consistent with MG-493 (pauses never retried) and MG-372 (bounded chains)? [Consistency, Spec §FR-012]
- [x] CHK014 - Does the switch requirement agree with MG-360 reassignable states and MG-376 refusal of uncertain tasks? [Consistency, Spec §FR-009]

## Acceptance Criteria Quality

- [x] CHK015 - Can SC-002 (equal final transcript) be checked objectively for every interruption point? [Measurability, Spec §SC-002]
- [x] CHK016 - Are success criteria separated between mock evidence and any real-provider evidence (none claimed)? [Measurability, Spec §Assumptions]

## Scenario Coverage

- [x] CHK017 - Are recovery flows covered for both the memory reference store and a real SQLite file reopen? [Coverage, Plan §Testing]
- [x] CHK018 - Is a loop that already finished (success and failure) covered on resume? [Coverage, Spec §US2-6]
- [x] CHK019 - Is abandonment of an unknown turn covered, including its charge remaining? [Coverage, Spec §FR-003]

## Edge Case Coverage

- [x] CHK020 - Are corrupt or missing stored content, a changed initial request and a read-only workspace addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK021 - Is the loop bound including saved turns specified so resume cannot extend it? [Edge Case, Spec §FR-007]
- [x] CHK022 - Is adoption of a reservation in the wrong state or for another role/profile addressed? [Edge Case, Contract]

## Non-Functional Requirements

- [x] CHK023 - Is "no unintended network" stated for every resume path (overview, switch, renewal, resolution send nothing)? [Security, Spec §FR-002]
- [x] CHK024 - Are privacy limits for stored turn content (local only, not logged, not sent elsewhere) stated? [Privacy, Spec §FR-013]
- [x] CHK025 - Are lock/revision invariants preserved (propose tools stage drafts only; main never written by resume)? [Invariant, Spec §Edge Cases]
- [x] CHK026 - Is keyboard access explicitly out of scope for this data-level feature, with the host UI deferred? [Accessibility, Spec §Non-goals]
- [x] CHK027 - Is the evidence required (red log, targeted test logs, core-only build) stated? [Evidence, Quickstart]

## Dependencies & Assumptions

- [x] CHK028 - Is the dependency on the MG-372 retry policy and its caller loop documented? [Dependency, Plan §Summary]
- [x] CHK029 - Is the assumption that tool class decides repeat safety validated against the MG-361 table? [Assumption, Spec §Assumptions]
- [x] CHK030 - Is the absence of a provider idempotency key (reason for person decisions) sourced? [Assumption, Research R1]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; scripted mocks only; real smoke owner-pending and not claimed
