# Session Gate Requirements Quality Checklist: MG-376 Session integration gate

**Purpose**: Unit tests for the requirements of the session integration gate. Standard depth; audience: lead reviewer
before merge.
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; generated unchecked.

## Requirement Completeness

- [x] CHK001 - Is the crash state defined task by task for each mode (finished, waiting, dispatched-running, running)? [Completeness, Spec §FR-001, data-model.md]
- [x] CHK002 - Is the recovery order (session restart rule first, then journal recovery) specified? [Completeness, Clarifications]
- [x] CHK003 - Are the fingerprint's fields listed so equality is unambiguous? [Completeness, Spec §FR-007, contract]

## Requirement Clarity

- [x] CHK004 - Is "exact committed score" defined as content identity of main and the target branch? [Clarity, Spec §FR-003]
- [x] CHK005 - Is "no unapproved network" defined as a measurable census (attempt counts, dispatched count)? [Clarity, Spec §FR-004, §FR-007]
- [x] CHK006 - Is the provider switch defined as a person's new assignment version of an unfinished task? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK007 - Are stale-result outcomes consistent with MG-367 (refused) and MG-368/369 (held)? [Consistency, Spec US3]
- [x] CHK008 - Is the uncertain-request settlement consistent with MG-341 and MG-370 (person's decision, task status kept)? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [x] CHK009 - Are the success criteria countable (3 of 3 modes, 0 requests, 0 stale overwrites)? [Measurability, Spec §SC-001..SC-003]
- [x] CHK010 - Is the two-store requirement (real file and in-memory) stated? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK011 - Is idempotent repeated recovery covered? [Recovery, Spec US1-3]
- [x] CHK012 - Are refusals (agent actor, invalid profile, non-reassignable state) covered? [Exception Flow, Spec Edge Cases]
- [x] CHK013 - Is read-only reopen covered or explicitly scoped out? [Edge Case, Spec Edge Cases]

## Non-Functional and Evidence

- [x] CHK014 - Is it explicit that no provider object is constructed and no real network is used? [Evidence, Spec Assumptions]
- [x] CHK015 - Is the relation to the existing process-kill crash matrix stated (not repeated)? [Assumption, Spec Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; classified bounded retries, frozen-base parallel workers with a single writer and shared budget, durable critique iterations, staged full-song variants and the three-mode session gate cross-checked against tests.
