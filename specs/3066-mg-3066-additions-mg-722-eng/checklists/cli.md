# CLI Contract Requirements Checklist: MG-3066 Time budget for `studio validity metamorphic`

**Purpose**: Validate that the time-budget requirements are complete, clear and testable
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is the accepted value range of `--max-seconds` stated, with the refusal code and exit code for other values? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the point at which the budget is compared with the elapsed time stated (before each pair, from the census start)? [Completeness, Spec §FR-002]
- [ ] CHK003 - Are all fields of the `time_budget` record defined with their meaning? [Completeness, Spec §FR-003, data-model.md]
- [ ] CHK004 - Are the catalog and documentation updates required? [Completeness, Spec §FR-006, §FR-007]

## Requirement Clarity

- [ ] CHK005 - Is "stopped" defined unambiguously (at least one pair not run for the budget)? [Clarity, Spec §FR-003]
- [ ] CHK006 - Is it clear that a started pair always finishes, so the overrun is bounded by one pair? [Clarity, Spec §Edge Cases, §SC-003]
- [ ] CHK007 - Is the order of budget-skipped entries specified? [Clarity, Spec §FR-002a]

## Requirement Consistency

- [ ] CHK008 - Does the outcome rule (violations first, then incomplete) agree with MG-722's existing precedence? [Consistency, Spec §FR-004, data-model.md]
- [ ] CHK009 - Are other skip reasons kept distinct from `time_budget` and excluded from `pairs_not_run`? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK010 - Can SC-001 (exactly k pairs run) be measured without a real clock? [Measurability, Spec §SC-001, §Assumptions]
- [ ] CHK011 - Is the planted fault for the acceptance test stated? [Traceability, Spec §User Story 1]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are the zero budget, ample budget, mid-run stop and stop-after-violation cases each covered? [Coverage, Spec §User Story 1]
- [ ] CHK013 - Is the canary component's behaviour with the budget stated? [Coverage, Spec §Edge Cases]
- [ ] CHK014 - Is the behaviour of counterexample files for unrun pairs stated? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 - Are request documents and script lines covered as routes? [Coverage, Spec §FR-002a]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK016 - Is byte identity without the option required and tied to existing goldens? [Non-Functional, Spec §FR-005, §SC-004]
- [ ] CHK017 - Is the loss of byte reproducibility for a budget-stopped run stated as an accepted trade-off? [Assumption, Spec §Assumptions]
- [ ] CHK018 - Is the scope limited to `metamorphic` with the reason for leaving `levels` and `matrix` out? [Scope, Spec §Assumptions]

## Notes

- Reviewed right after generation and before `/speckit-analyze` (project rule).
