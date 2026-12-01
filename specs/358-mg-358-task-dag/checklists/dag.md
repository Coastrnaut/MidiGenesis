# DAG Requirements Quality Checklist: MG-358 Task DAG

**Purpose**: A reviewer-owned check of the quality of the task-DAG requirements. It reviews the requirements, not the implementation.
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer has judged that the requirement meets the quality criterion. It does not mean the implementation is done.

## Requirement Completeness

- [x] CHK001 - Are all eight kinds mapped to exactly one existing role profile? [Completeness, Spec §FR-002]
- [x] CHK002 - Is the precedence table complete for every kind, including kinds with no prerequisites? [Completeness, Spec §FR-010]
- [x] CHK003 - Are the refusal codes defined for every invalid add (key, duplicate, unknown, self, limit, region, role, cycle)? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK004 - Is "overlap" defined precisely, including the whole-song region? [Clarity, Spec §FR-003]
- [x] CHK005 - Is "independent" defined as mutual non-reachability rather than "no direct edge"? [Clarity, Spec §FR-009]
- [x] CHK006 - Is the tie-break rule for the topological order stated? [Clarity, Spec §FR-007]
- [x] CHK007 - Is the plan key format specified, and stable under section renames? [Clarity, Spec §FR-004, §Assumptions]

## Requirement Consistency

- [x] CHK008 - Does the default plan task count (4 + 4N) match User Story 1 and SC-002? [Consistency, Spec §SC-002]
- [x] CHK009 - Is the readiness rule ("only succeeded") consistent with the MG-357 lifecycle and the clarifications? [Consistency, Spec §FR-008]
- [x] CHK010 - Is the idempotent duplicate-edge rule consistent with the edge uniqueness of the stored dependency table? [Consistency, Spec §Clarifications]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are cycle scenarios specified for direct, multi-step and stored (loaded) cycles? [Coverage, Spec §User Story 2]
- [x] CHK012 - Is blocked-task reporting defined for failed, waiting-approval, uncertain and cancelled prerequisites? [Coverage, Spec §User Story 3]
- [x] CHK013 - Are empty forms and overlapping or zero-length sections addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional and Dependencies

- [x] CHK014 - Are the size bounds quantified (tasks, prerequisites, sections, bars)? [Non-Functional, Spec §Edge Cases]
- [x] CHK015 - Is the persistence hand-off to MG-359 (plan keys to task ids, edges to stored dependencies) documented? [Dependency, Spec §FR-011]
- [x] CHK016 - Is the Qt-free, pure, deterministic constraint stated and measurable? [Non-Functional, Spec §FR-012, §SC-005]

## Notes

- Every item is left unchecked for the lead reviewer.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; durability/orchestration rules cross-checked against the fault-injection, crash and lifecycle tests and the lead-assigned integration (unified store, budget link, move-only permit).
