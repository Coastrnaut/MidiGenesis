# CLI Contract Requirements Checklist: MG-2215 Bounded standard-input request read

**Purpose**: Validate that the requirements for the bounded `--request -` read are complete, clear and testable
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is the size limit stated as an exact byte count with its inclusive/exclusive boundary? [Completeness, Spec §FR-001, Edge Cases]
- [ ] CHK002 - Is the time limit stated with its value and the moment it is measured from? [Completeness, Spec §FR-002]
- [ ] CHK003 - Are both refusal codes, their exit codes and their message wording specified? [Completeness, Spec §FR-001, §FR-002, contracts/request-read.md]
- [ ] CHK004 - Are all routes that accept `--request -` named, including both studio hosts? [Completeness, Spec §FR-003]
- [ ] CHK005 - Is the documentation of the limit and the new code required? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK006 - Is "nothing was executed" defined in terms a test can observe (head and version count unchanged, no store opened)? [Clarity, Spec §FR-004, §SC-003]
- [ ] CHK007 - Is "ends promptly" after a timeout bounded or tied to a measurable outcome? [Clarity, Spec §FR-007, §SC-002]
- [ ] CHK008 - Is it clear which refusal wins when the size and time limits are reached together? [Clarity, data-model.md]

## Requirement Consistency

- [ ] CHK009 - Is the exit code of `ws.command.timeout` consistent with the existing `ws.command.*` family mapping? [Consistency, Spec §FR-005, research.md R3]
- [ ] CHK010 - Do the clarifications (fixed limit, whole-read limit, discarded bytes) agree with the FRs and edge cases with no leftover contradiction? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK011 - Are SC-001 and SC-002 measurable with explicit upper and lower times? [Measurability, Spec §SC-001, §SC-002]
- [ ] CHK012 - Is the acceptance test named, with its planted fault stated? [Traceability, Spec §Assumptions, User Story 1]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are the stalled-oversize, stalled-partial, slow-drip and normal cases each covered by a scenario or edge case? [Coverage, Spec §User Stories, Edge Cases]
- [ ] CHK014 - Is the read-error case defined? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 - Is the request-file route explicitly excluded from the time limit and kept unchanged? [Scope, Spec §FR-006, Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK016 - Is the requirement that existing goldens stay byte-identical stated? [Non-Functional, Spec §FR-006, §SC-004]
- [ ] CHK017 - Are privacy expectations for the discarded partial request stated (not stored, not logged)? [Privacy, Spec §Clarifications, plan.md Constitution Check VII]
- [ ] CHK018 - Is the Qt-free constraint on the shared reader recorded? [Constraint, plan.md Technical Context]
- [ ] CHK019 - Is the assumption that 30 seconds is enough for any well-behaved producer stated with its reason? [Assumption, Spec §Assumptions]

## Notes

- Reviewed right after generation and before `/speckit-analyze` (project rule); `/speckit-implement` reads the markers.
