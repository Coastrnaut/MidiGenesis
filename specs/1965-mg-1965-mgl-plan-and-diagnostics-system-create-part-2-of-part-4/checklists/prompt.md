# Prompt Requirements Quality Checklist: marked defaults (MG-1965)

**Purpose**: Unit tests for the requirements of the request text, stored fields and the new-songs-only rule (reviewer-owned)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 - Are the exact words of both marked lines written out? [Completeness, Spec §FR-002, contracts/plan-defaults.md]
- [ ] CHK002 - Is it stated that repair turns carry the same marks as the first request? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the stored marker on the request event named with its value and its absence rule? [Completeness, Spec §FR-005, data-model.md]
- [ ] CHK004 - Is the flow record field named with its value and when it is written? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK005 - Is "the person set them" defined by one existing source (the draft's defaults marks)? [Clarity, Spec §Assumptions]
- [ ] CHK006 - Is it clear which clients turn the option on and which do not? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK007 - Is the request-only scope consistent with FR-006 (stored session brief unchanged)? [Consistency, Spec §FR-006, research.md R1]
- [ ] CHK008 - Are the marks' words consistent with both unstated-value rules (plan decides; program value stays)? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK009 - Are the line counts (2 marked, 0 plain; 2 plain, 0 marked) stated for each brief kind? [Measurability, Spec §SC-001, §SC-002]
- [ ] CHK010 - Is byte-identity with the option off stated as a digest comparison? [Measurability, Spec §SC-003]
- [ ] CHK011 - Is the planted fault defined so the test fails on a plain "Tempo: 120 BPM" for an unstated tempo? [Measurability, Spec §FR-008]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Is a brief that states only one of tempo and metre covered? [Coverage, Spec §US2/AC3]
- [ ] CHK013 - Is the resumed old flow (record without the field) covered with its expected request? [Coverage, Spec §US3/AC2]
- [ ] CHK014 - Are prompt version 1 and the registered-run client named as unchanged? [Edge Case, Spec §Edge Cases]

## Non-Functional and Dependencies

- [ ] CHK015 - Is "no provider is contacted" stated for the tests? [Non-Functional, Spec §FR-009]
- [ ] CHK016 - Is the dependency on the existing divergence rule recorded as unchanged? [Dependency, Spec §FR-004]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
