# Request Ids Requirements Quality Checklist: MG-2775

**Purpose**: Unit tests for the requirements of stable request and attempt ids across resume
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirements-quality item met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are all log line kinds that must carry the ids listed by name? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the source of the request id defined so it is the same in every process? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the source of the attempt number defined? [Completeness, Spec §FR-003]
- [ ] CHK004 - Is the fate of the existing per-process send id stated? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK005 - Are the two field names given exactly? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is the behaviour of a run without a checkpoint stated? [Clarity, Spec §US1 scenario 4]
- [ ] CHK007 - Is "served from the checkpoint" defined for both single-turn requests and tool loops? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK008 - Do FR-001, the clarifications and the edge cases agree on the API backend's lines? [Consistency]
- [ ] CHK009 - Do the edge case on a new attempt and FR-003 agree on how attempt numbers change? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK010 - Are SC-001..SC-004 stated as percentages or counts that can be checked objectively? [Measurability, Spec §SC]
- [ ] CHK011 - Is the planted fault defined so the acceptance test can show it fails? [Coverage, Spec §FR-007]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Is an uncertain request (answer lost) covered with its expected ids? [Coverage, Spec §US1 scenario 3]
- [ ] CHK013 - Is a checkpoint written before this feature covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 - Is the uniqueness of a request id within one process stated? [Coverage, Spec §US1 scenario 1]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK015 - Are the no-send rules (fakes only, no `claude`, no provider, no spend) stated? [Non-Functional, Spec §FR-006]
- [ ] CHK016 - Is the boundary of changed files (no product CLI change) stated? [Dependency, Spec §Assumptions]
- [ ] CHK017 - Is the predecessor named? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads this checklist's state but does not change its markers.
