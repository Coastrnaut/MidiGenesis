# Budget ledger requirements quality checklist: MG-485 Provider budget ledger

**Purpose**: Reviewer-owned unit tests for the MG-485 requirements (concurrency, restart, network, durability, privacy, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is complete. `/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [ ] CHK001 - Are all limit dimensions (requests, input tokens, output tokens, cost) and their "unlimited" value defined? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is every attempt state and its allowed transitions documented, including terminal states? [Completeness, Spec §FR-005, data-model]
- [ ] CHK003 - Are charging rules defined for every state, including cancelled after dispatch? [Completeness, Spec §FR-006, data-model]
- [ ] CHK004 - Is the behaviour defined when the reservation cannot be stored (read-only workspace, storage failure)? [Completeness, Spec Edge Cases]
- [ ] CHK005 - Is the schema upgrade path for existing version-1 workspaces specified? [Completeness, Spec §FR-009]

## Requirement Clarity

- [ ] CHK006 - Is "worst-case usage" defined precisely enough (input estimate, output maximum, cost rounding)? [Clarity, Clarifications, research R2/R5]
- [ ] CHK007 - Is "cannot overspend" stated as an inequality over charges plus open reservations for both role and session budgets? [Clarity, Spec §FR-002]
- [ ] CHK008 - Is the meaning of "session" (label versus orchestration session) unambiguous? [Clarity, Assumptions]

## Requirement Consistency

- [ ] CHK009 - Are the persistent ledger and the MG-176 in-memory ledger described without conflicting authority? [Consistency, Spec §FR-010, Assumptions]
- [ ] CHK010 - Is the overrun rule consistent with "never exceed the configured limit" (overrun recorded, further reservations refused)? [Consistency, Spec US3-2, SC-001]

## Acceptance Criteria Quality

- [ ] CHK011 - Are SC-001..SC-004 measurable with stated thread counts and expected exact counts? [Measurability, Spec SC]
- [ ] CHK012 - Is restart retention measurable as equality of attempts, states and totals before and after reopen? [Measurability, Spec SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are concurrent callers through separate store handles (not only the writer queue) covered? [Coverage, Spec §FR-003]
- [ ] CHK014 - Are double settlement, unknown attempt, negative limits and unknown price covered? [Edge Case, Spec Edge Cases]
- [ ] CHK015 - Is recovery after interruption specified to send nothing and to keep charges? [Recovery, Spec §FR-007]
- [ ] CHK016 - Is retry accounting (new attempt, new reservation) specified so duplicates cannot be hidden? [Coverage, Spec §FR-011]

## Non-Functional: network, durability, privacy, human control, accessibility

- [ ] CHK017 - Is it explicit that a refused reservation produces zero outbound requests? [Security, Spec SC-004]
- [ ] CHK018 - Is durability tied to the workspace's committed transaction before dispatch (not timers or memory)? [Durability, Spec §FR-002, plan]
- [ ] CHK019 - Are stored text fields bounded and excluded from prompts, responses, keys, e-mail and paths? [Privacy, Spec §FR-012]
- [ ] CHK020 - Is the absence of automatic sending or retry on reopen stated (human control)? [Human control, Spec US2]
- [ ] CHK021 - Is the absence of UI (and therefore of keyboard/accessibility requirements) in this feature stated, with UI deferred? [Gap, Accessibility]
- [ ] CHK022 - Do lock/revision invariants stay untouched (the ledger writes no revisions, branches or locks)? [Consistency, plan]

## Dependencies, Assumptions and Evidence

- [ ] CHK023 - Are dependencies on MG-176, MG-482, MG-484 and the workspace store/queue documented? [Dependency, Spec Design basis]
- [ ] CHK024 - Is it stated that only mock providers are used and that real-provider validation is out of scope? [Assumption, Spec Assumptions]
- [ ] CHK025 - Are evidence logs (red phase, Release build, targeted tests, core-only build) required? [Traceability, quickstart]

## Notes

- Generated for reviewer use; left unchecked by the agent.
