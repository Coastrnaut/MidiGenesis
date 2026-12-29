# File Safety Requirements Checklist: MG-4876 replacing a bundle never removes other files

**Purpose**: Unit tests for the requirements: which files count as the person's, when the export refuses, what it says
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Review Ownership**: reviewer-owned. `[x]` means the reviewer found the requirement well written; it does not mean that code is
done. Every box is left open for an outside judge.

## Requirement Completeness

- [ ] CHK001 Is "other file" defined for files, folders, links and folders that cannot be read, at any depth? [Completeness, Spec §Key Entities, §Edge Cases]
- [ ] CHK002 Are all routes that replace a bundle named, each with its exit code? [Completeness, Spec §FR-005, contracts/refusal.md]
- [ ] CHK003 Are the moments of the check specified, and what each leaves behind? [Completeness, Spec §FR-002, §FR-004]

## Requirement Clarity

- [ ] CHK004 Is the message specified for one file, for a deep file and for more than 10 files? [Clarity, Spec §FR-003, §Edge Cases]
- [ ] CHK005 Is it clear what happens to an edited file that the manifest names? [Clarity, Spec §Clarifications, §Edge Cases]

## Requirement Consistency

- [ ] CHK006 Do the requirements with and without the replace choice agree between the clarification, FR-005 and the contract? [Consistency]
- [ ] CHK007 Does the rule agree with MG-1041 (put-back folder, edited bundle, empty folder) and with MG-4755 (the song in the folder)? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK008 Can each success criterion be decided from bytes, exit codes and messages? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK009 Is a planted fault asked for in each story? [Acceptance Criteria, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK010 Are requirements defined for a file that arrives while the export runs? [Coverage, Spec §User Story 3]
- [ ] CHK011 Is it justified that the system's own files are left out of the rule? [Assumption, Spec §Clarifications]
- [ ] CHK012 Is the remaining moment in which a file can be lost named? [Edge Case, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
