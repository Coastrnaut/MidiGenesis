# Test Requirements Quality Checklist: MG-3075 static-harmony finding and commentary limit

**Purpose**: Validate that the test requirements of MG-3075 are complete, clear and measurable before tasks
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion satisfied; `/speckit-implement` reads these markers
but does not change them.

## Requirement Completeness

- [ ] CHK001 - Are both ledger acceptance items (AC-1 static harmony, AC-2 600-character commentary) mapped to at least one functional requirement? [Completeness, Spec §FR-001..FR-003]
- [ ] CHK002 - Are the exact expected bars, chord and span of each static-harmony finding on the fixture stated? [Completeness, Spec §US1.1]
- [ ] CHK003 - Is the expected fallback reason text for a refused commentary stated? [Completeness, Spec §US2.2]

## Requirement Clarity

- [ ] CHK004 - Is the "more than the limit" boundary stated so that a hold equal to the limit is unambiguously not reported? [Clarity, Spec §Edge Cases]
- [ ] CHK005 - Is it clear whether the commentary limit counts bytes or characters? [Clarity, Spec §Clarifications]

## Scenario and Edge Case Coverage

- [ ] CHK006 - Are both sides of each boundary covered (limit 1 found / 2 not found; 9 bars found / 8 not found; 600 kept / 601 refused)? [Coverage, Spec §US1, §US2]
- [ ] CHK007 - Is the effect of a refused commentary on the symbolic findings specified? [Coverage, Spec §US2.2]
- [ ] CHK008 - Is the static-harmony finding's effect on the warning count specified? [Coverage, Spec §US1.4]

## Acceptance Criteria Quality

- [ ] CHK009 - Are planted faults named for each acceptance item so the tests are shown to detect regressions? [Measurability, Spec §SC-002, §SC-003]
- [ ] CHK010 - Is the CTest name that must pass named? [Measurability, Spec §SC-001]

## Constraints and Assumptions

- [ ] CHK011 - Is it stated that only a scripted mock provider is used and no live model is contacted? [Constraint, Spec §FR-005]
- [ ] CHK012 - Is it stated that no golden, fixture, fixture hash, metric or CHART input changes? [Constraint, Spec §FR-004]
- [ ] CHK013 - Is it stated where the planted 9-bar hold lives, so no fixture file is added? [Assumption, Spec §Assumptions]

## Notes

- Items are reviewed against spec.md, plan.md and research.md before `/speckit-analyze`.
