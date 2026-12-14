# Lane Locks Checklist: Independent per-lane locks

**Purpose**: Unit tests for the requirements of MG-3583 (lane identity of locks, summary compatibility, reopen and export)
**Created**: 2026-12-14
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirements-quality criterion met. Reviewed by the feature agent against spec.md, plan.md and contracts/lane-locks.md before analyze.

## Requirement Completeness

- [x] CHK001 Are the refusal cases of a lock by reference (ambiguous, unknown) and the "song unchanged" outcome specified? [Completeness, Spec §FR-001]
- [x] CHK002 Is the no-change case (locking a locked lane) stated as a requirement and not only an edge case? [Completeness, Spec §FR-001] (fixed in review: it was only an edge case)
- [x] CHK003 Is it stated which lanes get an ID in the summary (shared or empty name) and in which order? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK004 Is "across export" defined, including that MIDI files carry no lock? [Clarity, Spec §Clarifications, §Assumptions]
- [x] CHK005 Is the saved key name (`track_ids`) and its absence rule given? [Clarity, Spec §FR-003, Contract]

## Requirement Consistency

- [x] CHK006 Is FR-003's optional key consistent with SC-002's byte identity? [Consistency]
- [x] CHK007 Are the lane-reference rules the same as MG-3580's (no new syntax)? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK008 Are SC-001..SC-003 countable (lanes changed, percent of summaries, percent of comparisons)? [Measurability]
- [x] CHK009 Does each story have Given/When/Then and an independent test? [Acceptance Criteria]

## Scenario and Edge Case Coverage

- [x] CHK010 Are reorder, rename into a shared name and empty names covered? [Coverage, Spec §US1, §Clarifications, §Edge Cases]
- [x] CHK011 Is the separation of lane locks and note locks stated? [Coverage, Spec §Clarifications]

## Dependencies and Assumptions

- [x] CHK012 Is the reliance on MG-829 (ID-based save check) and MG-3582 (per-port songs) named? [Dependency, Spec §What exists today]
