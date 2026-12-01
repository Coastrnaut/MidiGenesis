# Assignment Requirements Quality Checklist: MG-360 Task assignment

**Purpose**: A reviewer-owned check of the quality of the task-assignment requirements. It reviews the requirements, not the implementation.
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer has judged that the requirement meets the quality criterion. It does not mean that the implementation is done.

## Attribution Completeness

- [x] CHK001 - Are all six assignment fields (role, provider profile, scope, base revision, constraints, seed) specified, together with their bounds? [Completeness, Spec §FR-001, §FR-005..007]
- [x] CHK002 - Is attribution (actor, reason, time, version) required for every change, including the initial version? [Completeness, Spec §FR-001, §FR-002]

## Reassignment Rules

- [x] CHK003 - Is the set of reassignable task states explicit, with a rationale for each excluded state? [Clarity, Spec §FR-003, §Clarifications]
- [x] CHK004 - Is the effect of reassignment on task state defined (no change, no revival of cancelled tasks)? [Clarity, Spec §Clarifications, §Assumptions]
- [x] CHK005 - Is the "no change → nothing stored" rule specified? [Edge Case, Spec §FR-008]

## No Score Change

- [x] CHK006 - Is it stated as a measurable requirement that reassignment creates no revision and moves no branch head? [Measurability, Spec §FR-009, §SC-002]

## Validation

- [x] CHK007 - Is the provider profile id format specified precisely enough to exclude anything shaped like a credential? [Clarity, Spec §FR-005, §Edge Cases]
- [x] CHK008 - Is the offline-only role rule consistent with the MG-484 routing contract? [Consistency, Spec §FR-005]
- [x] CHK009 - Is the base revision rule (the target branch's first-parent history, up to 1000 steps back) defined? [Clarity, Spec §FR-007, §Clarifications]
- [x] CHK010 - Are task constraints distinguished from song constraints? [Clarity, Spec §Clarifications]

## Concurrency and Persistence

- [x] CHK011 - Is refusal of a stale version defined, together with its error? [Completeness, Spec §FR-008]
- [x] CHK012 - Is assignment history required to survive a reopen of the workspace, on both stores? [Coverage, Spec §FR-010, §SC-004]
- [x] CHK013 - Is the boundary with consent and availability checks at dispatch (MG-486+) documented? [Dependency, Spec §Assumptions]

## Notes

- Every item is left unchecked for the lead reviewer.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; durability/orchestration rules cross-checked against the fault-injection, crash and lifecycle tests and the lead-assigned integration (unified store, budget link, move-only permit).
