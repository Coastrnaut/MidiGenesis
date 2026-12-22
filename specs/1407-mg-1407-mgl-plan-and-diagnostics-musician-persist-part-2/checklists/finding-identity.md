# Finding identity Checklist: Name the offending item in failure reports (MG-1407)

**Purpose**: Unit tests for the requirements of the failure-finding identity (stable code, offending name, case apart)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the code defined for every finding kind the report can contain? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the offending name defined for every finding kind, including whole-run harness failures? [Completeness, Spec §FR-002, Edge Cases]
- [x] CHK003 - Is the failure report in scope named, and are other reports' existing codes accounted for? [Completeness, Spec §Scope, Assumptions]

## Requirement Clarity

- [x] CHK004 - Is "stable" made precise (built from the kind only, never the case number or seed)? [Clarity, Spec §FR-001, §FR-003]
- [x] CHK005 - Is "the case or run id" identified as the case number and the run seed? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK006 - Do the name rules in the requirements, the clarifications and the contract agree kind by kind? [Consistency, Spec §FR-002, Clarifications]
- [x] CHK007 - Is the report-version decision consistent between the clarification and FR-004? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [x] CHK008 - Is the two-run comparison measurable (same set of code and name pairs, at least one case number differs)? [Measurability, Spec §SC-001]
- [x] CHK009 - Is the planted fault of the test described so that its catch can be judged (a code built from the case number)? [Measurability, Spec §FR-005, §SC-003]
- [x] CHK010 - Is every acceptance scenario in Given/When/Then form? [Acceptance Criteria, Spec §User Story 1]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are repeated findings of one fault in a single run addressed? [Coverage, Spec §Edge Cases]
- [x] CHK012 - Is the no-findings report addressed (byte-identical to today)? [Edge Case, Spec §Edge Cases]

## Dependencies, Compatibility and Constraints

- [x] CHK013 - Are existing readers of the report (kind, stage, case, detail unchanged) protected by a stated rule? [Compatibility, Spec §FR-004]
- [x] CHK014 - Is the out-of-scope studio summary list named with its follow-up? [Dependency, Spec §Clarifications]
- [x] CHK015 - Are the offline, deterministic and Qt-free constraints stated? [Constraint, Spec §Assumptions]
- [x] CHK016 - Is the rule that no existing diagnostic code is renamed or reused respected by the new codes? [Constraint, Plan §Constitution Check]

## Notes

- `/speckit-implement` reads these markers; it does not change them.
