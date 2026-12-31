# File Safety Requirements Checklist: MG-4876 replacing a bundle never removes other files

**Purpose**: Unit tests for the requirements: which files count as the person's, when the export refuses, what it says
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Review Ownership**: reviewer-owned. `[x]` means the reviewer found the requirement well written; it does not mean that code is
done. Every box is left open for an outside judge.

**"g34d" beside a tick**: independent reader, yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 2 (kept as reads-g34d-block2.md, sha256 577f85c8a9), read at cd0451833d. Ticked by hand from that report on 2026-12-30.

## Requirement Completeness

- [x] CHK001 (g34d) Is "other file" defined for files, folders, links and folders that cannot be read, at any depth? [Completeness, Spec §Key Entities, §Edge Cases]
- [x] CHK002 (g34d) Are all routes that replace a bundle named, each with its exit code? [Completeness, Spec §FR-005, contracts/refusal.md]
- [x] CHK003 (g34d) Are the moments of the check specified, and what each leaves behind? [Completeness, Spec §FR-002, §FR-004]

## Requirement Clarity

- [x] CHK004 (g34d) Is the message specified for one file, for a deep file and for more than 10 files? [Clarity, Spec §FR-003, §Edge Cases]
- [x] CHK005 (g34d) Is it clear what happens to an edited file that the manifest names? [Clarity, Spec §Clarifications, §Edge Cases]

## Requirement Consistency

- [x] CHK006 (g34d) Do the requirements with and without the replace choice agree between the clarification, FR-005 and the contract? [Consistency]
- [x] CHK007 (g34d) Does the rule agree with MG-1041 (put-back folder, edited bundle, empty folder) and with MG-4755 (the song in the folder)? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK008 (g34d) Can each success criterion be decided from bytes, exit codes and messages? [Measurability, Spec §SC-001..SC-004]
- [x] CHK009 (g34d) Is a planted fault asked for in each story? [Acceptance Criteria, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK010 (g34d) Are requirements defined for a file that arrives while the export runs? [Coverage, Spec §User Story 3]
- [x] CHK011 (g34d) Is it justified that the system's own files are left out of the rule? [Assumption, Spec §Clarifications]
- [x] CHK012 (g34d) Is the remaining moment in which a file can be lost named? [Edge Case, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
