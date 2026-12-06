# Research-only Requirements Quality Checklist: Studio action audit

**Purpose**: Validate that the audit's requirements are complete, clear, consistent and traceable before tasks
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Are all four row sections (IA, legacy, MCP, experiment) required with their source named? [Completeness, Spec §FR-001..FR-004]
- [x] CHK002 Is the coverage vocabulary (studio, planned, none, legacy, mcp, unmapped) defined for every section? [Completeness, Spec §FR-001..FR-003, data-model.md]
- [x] CHK003 Are the defect kinds that fail the governance check enumerated? [Completeness, Spec §FR-006, contracts/audit.md]
- [x] CHK004 Is the experiment command extraction rule (which spans, which sections) specified? [Completeness, plan Inputs]

## Requirement Clarity

- [x] CHK005 Is "legacy command" defined precisely (which programs, subcommand expansion, what is skipped)? [Clarity, Spec §FR-002, plan Inputs]
- [x] CHK006 Is "violation" defined (which programs count, where it is counted and listed)? [Clarity, Spec §FR-004]
- [x] CHK007 Are the IA counts stated as read from the file rather than fixed numbers? [Clarity, Spec Assumptions]

## Requirement Consistency

- [x] CHK008 Do the Clarifications (C++ generator, output location) agree with plan Assumptions and research decisions? [Consistency, Spec §Clarifications, plan Assumptions]
- [x] CHK009 Do FR-002/FR-003 coverage kinds agree with the data model and contract? [Consistency]

## Acceptance Criteria Quality

- [x] CHK010 Are success criteria measurable (100% rows, violation count reported, planted cases fail)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK011 Does each acceptance scenario map to a named test or the self-test, with evidence named? [Traceability, plan Test mapping]

## Scenario and Edge Case Coverage

- [x] CHK012 Are negative cases (unmapped item, stale map entry, unknown command, hidden violation, stale file) specified with Given/When/Then or edge cases? [Coverage, Spec §US1-US4, Edge Cases]
- [x] CHK013 Is the behaviour for a duplicate IA id and non-usage help lines defined? [Edge Case, Spec §Edge Cases]

## Constraints, Dependencies and Assumptions

- [x] CHK014 Are offline, no-provider and read-only use of the frozen entries stated? [Constraint, Spec §FR-009]
- [x] CHK015 Is the "regenerated, never hand-edited" rule bounded (which file is the one hand-edited input)? [Constraint, Spec §FR-008]
- [x] CHK016 Is the predecessor (R6-062 catalog) and its machine-readable form named as an input? [Dependency, plan Inputs]

## Notes

- `/speckit-implement` reads checklist state; it does not modify markers.
