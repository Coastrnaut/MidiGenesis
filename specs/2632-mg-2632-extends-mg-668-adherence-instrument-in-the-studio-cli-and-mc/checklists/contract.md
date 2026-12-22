# Baseline Contract Requirements Checklist: MG-2632

**Purpose**: Validate that the omitted-target baseline requirements are complete, clear and testable
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are the default values named exactly, with their source? [Completeness, Spec §FR-002, §Assumptions]
- [x] CHK002 - Are all fields of a baseline entry and of the attainment summary defined? [Completeness, Spec §FR-002, §FR-003]
- [x] CHK003 - Are both routes (CLI flag and MCP input) required, with where the part appears in each? [Completeness, Spec §FR-001, contracts/baseline.md]
- [x] CHK004 - Are catalog, MCP schema and docs updates required? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 - Is "target equals the default" defined per field type (numeric tempo, metre text, key spelling)? [Clarity, Spec §Edge Cases, research.md R4]
- [x] CHK006 - Is it clear which fields count toward `given` (all given fields of both parts, length and sections included)? [Clarity, Spec §FR-003]
- [x] CHK007 - Is the handling of a null verdict in the counts stated? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK008 - Do the clarifications (plan-only runs, explicit defaults, no effect on outcome) agree with the FRs? [Consistency, Spec §Clarifications, §FR-005]
- [x] CHK009 - Is the MCP behaviour without `plan` stated and consistent with the CLI (which always has a plan)? [Consistency, contracts/baseline.md]

## Acceptance Criteria Quality

- [x] CHK010 - Are SC-001 and SC-002 objectively measurable? [Measurability, Spec §SC-001, §SC-002]
- [x] CHK011 - Is the acceptance test named with its planted fault? [Traceability, Spec §User Story 1]

## Scenario Coverage

- [x] CHK012 - Are default-valued, non-default and key-default scenarios each given? [Coverage, Spec §User Story 1]
- [x] CHK013 - Is the no-flag scenario tied to the evidence goldens? [Coverage, Spec §User Story 2, §SC-003]

## Scope, Dependencies and Assumptions

- [x] CHK014 - Is the scope table explicit about which asks are built, proven by existing tests, or split? [Scope, Spec §Scope of this feature]
- [x] CHK015 - Do the AC-1/AC-8 claims name the existing tests that prove them? [Traceability, Spec §Scope of this feature]
- [x] CHK016 - Is each proposed split item described well enough to become its own id? [Completeness, Spec §Proposed split]
- [x] CHK017 - Is the offline, report-only computation stated? [Constraint, Spec §FR-007]

## Notes

- Reviewed right after generation and before `/speckit-analyze` (project rule).
