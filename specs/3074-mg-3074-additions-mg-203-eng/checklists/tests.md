# Test Requirements Quality Checklist: MG-3074 harmony templates and ensemble

**Purpose**: Validate that the MG-3074 test requirements are complete, clear and measurable before tasks
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion satisfied; `/speckit-implement` reads these markers
but does not change them.

## Requirement Completeness

- [ ] CHK001 - Is the type-to-role mapping stated for every section type, including the climax override? [Completeness, Spec §US1.1]
- [ ] CHK002 - Is the cadence goal stated for every one of the eight narrative roles? [Completeness, Spec §US1.2]
- [ ] CHK003 - Is the bar length at which the 8-chord templates apply stated? [Completeness, Spec §US1.2]

## Requirement Clarity

- [ ] CHK004 - Is it stated that the oracle is independent of the planner's own code? [Clarity, Spec §FR-001]
- [ ] CHK005 - Is "modal key" pinned to one tested key? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is the ensemble relation stated precisely (profile order, minus exclusions, minus noted energy omissions)? [Clarity, Spec §US2.1]

## Scenario and Edge Case Coverage

- [ ] CHK007 - Are both major and minor key qualities required for all eight roles? [Coverage, Spec §SC-002]
- [ ] CHK008 - Is a failure required when a template length is not reached, so coverage cannot silently shrink? [Coverage, Spec §Clarifications]
- [ ] CHK009 - Are the exclusion constraint (one per distinct role) and the all-excluded refusal both specified? [Coverage, Spec §US2.2, §US2.3, §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK010 - Are planted faults named for the template half and the ensemble half? [Measurability, Spec §SC-003, §SC-004]
- [ ] CHK011 - Is the CTest name that must pass named? [Measurability, Spec §SC-001]

## Constraints and Assumptions

- [ ] CHK012 - Is the offline-only constraint stated? [Constraint, Spec §FR-005]
- [ ] CHK013 - Is it stated that no golden, fixture, metric or CHART input changes? [Constraint, Spec §FR-004]

## Notes

- Reviewed against spec.md, plan.md and research.md before `/speckit-analyze`.
