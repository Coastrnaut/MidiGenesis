# Conversion Map Requirements Quality Checklist: Family D slice A

**Purpose**: Validate that the family D map and slice-plan requirements are complete, clear and testable before tasks
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirements-quality item satisfied; it says nothing about implementation.

## Requirement Completeness

- [ ] CHK001 Are all four kinds defined with the rule that assigns a file to each? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK002 Is the route of historical-parity rows (and of helpers used only by them) stated exactly? [Completeness, Spec §Clarifications]
- [ ] CHK003 Are all defect kinds of the map and slice checks enumerated, including a slice with no row? [Completeness, Spec §FR-002, §FR-003]
- [ ] CHK004 Are the slice-plan columns, including the expected-value source, required? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK005 Is the slice size bound stated as a number consistently between spec and data model? [Clarity, Spec §FR-003]
- [ ] CHK006 Is "family D" defined by a reproducible rule rather than a count? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [ ] CHK007 Does the planted-defect count in the success criteria match the enumerated defect kinds? [Consistency, Spec §SC-002]
- [ ] CHK008 Is the no-change guarantee (FR-004) consistent with the plan's file list? [Consistency, Spec §FR-004]

## Scenario and Edge Case Coverage

- [ ] CHK009 Is the shared-helper case (active and historical importers) addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK010 Is the stats parity oracle's protection stated? [Edge Case, Spec §Edge Cases]
- [ ] CHK011 Is the independence of expected values for the workspace oracles stated? [Coverage, Spec §Edge Cases]

## Dependencies and Open Items

- [ ] CHK012 Is the OD-R8-15 audit dependency for the tier move recorded as an open item, not done here? [Dependency, Spec §US3, §Assumptions]
- [ ] CHK013 Are the follow-up slice ids stated as placeholders pending the lead's split? [Assumption, Spec §Assumptions]
