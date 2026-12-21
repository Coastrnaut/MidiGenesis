# Archive Import Requirements Quality Checklist: MG-3814

**Purpose**: Unit tests for the requirements on progress steps, cancellation and clean-up of the archive import
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement quality met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Are the steps and their order listed? [Completeness, Spec §FR-002]
- [ ] CHK002 Is every way to cancel named (button, Escape, close button)? [Completeness, Spec §FR-004]
- [ ] CHK003 Is everything that must be gone after a cancel listed? [Completeness, Spec §FR-005]
- [ ] CHK004 Are the words and the code of a cancelled import given? [Completeness, Clarifications, contracts/import-progress.md]

## Requirement Clarity and Consistency

- [ ] CHK005 Is the delay between Cancel and the stop bounded by named points? [Clarity, Spec §SC-004, Clarifications]
- [ ] CHK006 Do FR-004 ("every step") and the edge case of an import that has just finished agree? [Consistency, Edge Cases]
- [ ] CHK007 Do the step names in the contract match FR-002? [Consistency, contracts/import-progress.md]
- [ ] CHK008 Is it stated that checks and the archive format do not change? [Clarity, Spec §FR-007]

## Scenario and Edge Case Coverage

- [ ] CHK009 Are damaged archives, existing targets and very small archives covered? [Coverage, Edge Cases]
- [ ] CHK010 Is a second import after a cancel covered? [Coverage, Spec §US2 scenario 2]
- [ ] CHK011 Is a cancel after the new folder has its name covered? [Edge Case, Clarifications]

## Acceptance Criteria and Non-Functional

- [ ] CHK012 Can every success criterion be counted? [Measurability, Spec §SC-001..004]
- [ ] CHK013 Is the state of the main window during the import defined? [Usability, Spec §FR-003]
- [ ] CHK014 Are accessible name and text (not only a bar) required? [Accessibility, Spec §FR-008]

## Notes
