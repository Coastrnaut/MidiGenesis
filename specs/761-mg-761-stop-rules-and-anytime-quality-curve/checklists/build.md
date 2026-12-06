# Build Requirements Quality Checklist: Stop rules and anytime-quality curve

**Purpose**: Validate that the MG-761 requirements for stop rules, anytime records and the state check are complete, clear and testable before tasks and implementation
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/stop-rules.md](../contracts/stop-rules.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean implementation is complete.

## Requirement Completeness

- [x] CHK001 - Are all eight rule names listed with the condition that triggers each? [Completeness, Spec §FR-001, §SC-001, Contract]
- [x] CHK002 - Are the default values of every rule stated (patience, margin, iterations, evaluation budget, session limits)? [Completeness, Spec §FR-002]
- [x] CHK003 - Are all fields of an anytime record enumerated? [Completeness, Spec §FR-005, Data model]
- [x] CHK004 - Are the state-check statuses and their recorded fields defined? [Completeness, Spec §FR-007]
- [x] CHK005 - Are the invalid settings and their refusal code defined? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK006 - Is "improvement" defined precisely, including the tie case and the margin? [Clarity, Spec §FR-003]
- [x] CHK007 - Is "one evaluation" defined as a compute unit separate from provider calls and tokens? [Clarity, Spec §FR-004]
- [x] CHK008 - Is the source of wall time stated so that runs are deterministic? [Clarity, Spec §FR-009, Assumptions]
- [x] CHK009 - Is the Chebyshev score's direction (lower is better) and its per-check input stated? [Clarity, Spec §FR-003, Plan §Design 2]
- [x] CHK010 - Is it stated when budget_requests applies (only runs that still ask the provider)? [Clarity, Spec §FR-001]

## Requirement Consistency

- [x] CHK011 - Is the rule order identical in the spec scenarios, FR-001, the plan and the contract? [Consistency]
- [x] CHK012 - Is the stop-policy-first order of the loop consistent with the MG-758 fallback named in the assumptions? [Consistency, Plan §Design 4, Spec §Assumptions]
- [x] CHK013 - Do the clarifications and the FRs agree on defaults, objective and compute unit? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK014 - Is each rule's acceptance a predicted stop iteration that can be compared exactly? [Measurability, Spec §SC-001]
- [x] CHK015 - Are monotonicity and the last-point equality stated as checkable conditions? [Measurability, Spec §FR-006, §SC-002]
- [x] CHK016 - Is the planted state mismatch defined as a measurable outcome (1/1)? [Measurability, Spec §SC-003]
- [x] CHK017 - Is determinism stated as identical records for identical inputs? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK018 - Are runs that end before any iteration covered (records and state check not_applicable)? [Edge Case, Spec §Edge Cases]
- [x] CHK019 - Is the treatment of lock-refused iterations for patience defined? [Edge Case, Spec §Edge Cases]
- [x] CHK020 - Is the timing of cancellation (between iterations only) defined? [Edge Case, Spec §Edge Cases]
- [x] CHK021 - Is the tie between two rules at the same check resolved? [Coverage, Spec §US1 scenario 7]

## Non-Functional, Dependencies and Assumptions

- [x] CHK022 - Are offline, zero-outbound, 0 USD and Qt-free constraints stated? [Non-Functional, Spec §FR-009]
- [x] CHK023 - Are the dependencies (MG-758 interface, MG-647 Chebyshev score, AutonomousMode usage) named? [Dependency, Plan §Technical Context]
- [x] CHK024 - Are the evidence locations (ctest log, anytime curve JSONL) named? [Traceability, Quickstart]
- [x] CHK025 - Is the hand-off of curve persistence and printing to MG-762/MG-767 stated so it is not in scope here? [Scope, Spec §Clarifications Q4]

## Notes

- Review 2026-12-06: CHK010 needed a spec fix (FR-001 now says budget_requests applies only to runs that still ask the provider, and budget_cost is "exceeds"). All 25 items met after that fix.
