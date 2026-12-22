# Budget Guards Requirements Quality Checklist: MG-2529

**Purpose**: Unit tests for the requirements of the concurrent budget guards (concurrency, safety, privacy, old route, CLI contract)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 Are all four admission rules (limits, retained context, cost policy, breaker) required to run in one atomic step? [Completeness, Spec §FR-004]
- [ ] CHK002 Is the breaker's reset path (who, how recorded, effect on the count) specified? [Completeness, Spec §FR-003, §FR-012]
- [ ] CHK003 Are the uncertainty view's groups exhaustively listed so every attempt has exactly one home? [Completeness, Spec §FR-008]
- [ ] CHK004 Are the CLI read-outs for eligibility and the view specified, including that they change nothing? [Completeness, Spec §FR-011]

## Requirement Clarity

- [ ] CHK005 Is "retained musical result" defined in observable terms? [Clarity, Spec §Assumptions]
- [ ] CHK006 Is the liveness bound quantified (time and outcome when exceeded)? [Clarity, Spec §FR-007]
- [ ] CHK007 Is "consecutive" failure defined, including which attempt states count and which are skipped? [Clarity, Spec §Edge Cases]
- [ ] CHK008 Is the eligibility answer's content (eligible, binding limit, calls that fit) specified? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK009 Do the eligibility rules match the single-call admission rules so both give the same verdict for N = 1? [Consistency, Spec §FR-005, §FR-006]
- [ ] CHK010 Is the unknown-price rule under a cost policy consistent with MG-485's `ws.budget.cost_unknown`? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK011 Are SC-001..SC-005 each measurable with a count, time or byte comparison? [Measurability, Spec §SC]
- [ ] CHK012 Does each of AC-1, AC-2 and AC-3 of the ledger trace to a user story and a success criterion? [Traceability]

## Scenario and Edge Coverage

- [ ] CHK013 Are refusal paths defined for every new rule (cost policy, breaker, plan size, busy store)? [Coverage, Exception Flow]
- [ ] CHK014 Is behaviour after a crash with open attempts covered for the breaker count and the view? [Coverage, Recovery, Gap]
- [ ] CHK015 Are mock attempts separated from real-model results in the view? [Coverage, Spec §Edge Cases]

## Safety and Privacy

- [ ] CHK016 Is it explicit that no new function sends, retries, resends or queues a call, and that nothing switches provider? [Safety, Spec §FR-007, §FR-011]
- [ ] CHK017 Is it explicit that new stored fields hold no prompts, responses, credentials, e-mail or paths, and tests make zero outbound connections? [Privacy, Spec §FR-010]

## Compatibility

- [ ] CHK018 Is the old route for workspaces without the new fields specified and measurable? [Compatibility, Spec §FR-009, §SC-005]
- [ ] CHK019 Is the studio window display named as a split rather than left implied? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these markers; it does not change them.
