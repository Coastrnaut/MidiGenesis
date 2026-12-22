# Test Requirements Quality Checklist: MG-3073 tonic ending, kept bars and pivot chord

**Purpose**: Validate that the MG-3073 test requirements are complete, clear and measurable before tasks
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion satisfied; `/speckit-implement` reads these markers
but does not change them.

## Requirement Completeness

- [ ] CHK001 - Is the tonic ending specified both when the last bar is free and when it is locked? [Completeness, Spec §US1]
- [ ] CHK002 - Are the exact bars of the planted harmony and which bar carries which kind of keep stated? [Completeness, Spec §US2.1]
- [ ] CHK003 - Is the reason text for each kind of kept bar stated? [Completeness, Spec §US2.2]

## Requirement Clarity

- [ ] CHK004 - Is "tonic ending" defined against the key's tonic rather than the first chord? [Clarity, Spec §Edge Cases]
- [ ] CHK005 - Is "never revised" scoped to chord revisions, with the dry-run lock check stated? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is the pivot property (all notes in both keys) stated instead of one fixed chord? [Clarity, Spec §Assumptions]

## Scenario Coverage

- [ ] CHK007 - Is the plan lock shown to hold without the hand lock? [Coverage, Spec §US2.3]
- [ ] CHK008 - Is a locked pivot bar covered, including what still changes? [Coverage, Spec §US3.2, §Clarifications]
- [ ] CHK009 - Is a minimum candidate count required so the checks cannot pass on an empty result? [Coverage, Spec §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK010 - Is a planted fault named for each of the three asserted behaviours? [Measurability, Spec §SC-002..SC-004]
- [ ] CHK011 - Is the CTest name that must pass named? [Measurability, Spec §SC-001]

## Constraints

- [ ] CHK012 - Are offline-only and unchanged fixture, golden and seeded output stated? [Constraint, Spec §FR-004, §FR-005]

## Notes

- Reviewed against spec.md, plan.md and research.md before `/speckit-analyze`.
