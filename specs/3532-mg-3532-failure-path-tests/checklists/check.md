# Check Requirements Checklist: Each failure, cancel and recovery path names its test

**Purpose**: Unit tests for the requirements of the MG-3532 table and its check
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 Is the scope of "every path" defined by named sources (guides, command-line and tool-server references, test-name search)? [Completeness, Spec §Assumptions, research.md]
- [x] CHK002 Are all table columns and their allowed values defined? [Completeness, Spec §FR-001, data-model.md]
- [x] CHK003 Are the three areas and three kinds each required where paths exist? [Completeness, Spec §SC-002]

## Requirement Clarity

- [x] CHK004 Is the syntax of several tests and of a guide reference stated exactly? [Clarity, Spec §Clarifications]
- [x] CHK005 Is "open" defined, including an open row that names a test? [Clarity, Spec §FR-003, Edge Cases]
- [x] CHK006 Is the heading match rule (whole text, any level) stated? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK007 Does the number of planted cases in the success criteria match the refusals listed in FR-004 and FR-005 and in the output contract? [Consistency, Spec §FR-006, SC-003, contracts/check-output.md]
- [x] CHK008 Is the boundary with the library fault map stated so the two tables do not overlap? [Consistency, Spec §Edge Cases, research.md]

## Acceptance Criteria Quality

- [x] CHK009 Is the success output defined so a pass can only be printed after every real and planted check? [Measurability, contracts/check-output.md, plan Constitution Check]
- [x] CHK010 Is a time limit given for the check? [Measurability, Spec §SC-004]

## Non-Functional and Dependencies

- [x] CHK011 Is the dependency on the build's registered test list (and so on a configured tree) stated? [Dependency, plan Technical Context]
- [x] CHK012 Is the gate registration (gate docs list) required? [Coverage, Spec §FR-007]
- [x] CHK013 Are the syntax limits of the table (no `;`, no square brackets) stated? [Assumption, data-model.md]

## Notes

- Reviewed 2026-12-18 against spec, plan, data model and contract: 13/13 met after one fix. CHK007 found 4 planted
  cases against 6 listed refusals; SC-003, the Independent Test, the contract and the quickstart now say 6.
