# Outcome Requirements Checklist: reproduce nothing compared (MG-3925)

**Purpose**: Requirement quality for the reproduce outcome, exit code, reason and unchanged records
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met (the note names the section); it does not
mean implementation is complete.

## Requirement Completeness

- [ ] CHK001 Is the condition for nothing_compared stated in countable terms (compared entries and differences)? [Completeness, Spec §FR-001]
- [ ] CHK002 Is the content of the reason (compared count and skipped count) specified? [Completeness, Spec §FR-002]
- [ ] CHK003 Is the exit code required for both the plain and the tracked run? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK004 Is "compared entry" defined so that the count is unambiguous? [Clarity, Spec §Assumptions]
- [ ] CHK005 Is the exit code value for nothing_compared named, not only "not 0"? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK006 Do FR-001 and FR-005 leave no overlap between nothing_compared, reproduced and differs? [Consistency, Spec §FR-001, §FR-005]
- [ ] CHK007 Is the outcome table in the contract consistent with the functional requirements? [Consistency, contracts/reproduce-outcome.md]

## Scenario and Edge Coverage

- [ ] CHK008 Is the case "0 compared entries but differences found" addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK009 Is the one-entry reproduced case kept as an acceptance scenario? [Coverage, Spec §User Story 1 scenario 3]

## Records and Readers

- [ ] CHK010 Is it stated that no recorded report or committed file changes, and that other outcomes keep their bytes? [Spec §FR-006, §Clarifications]
- [ ] CHK011 Are readers of the outcome (release assembly, track labels) named with the expected effect? [Dependency, Spec §Assumptions]
- [ ] CHK012 Is the record schema change (new outcome value, new field) named in the plan? [Traceability, plan.md §Files]

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
