# Folder Safety Checklist: A dry run refuses an output folder that holds a real run (MG-5356)

**Purpose**: Unit tests for the requirements: is it written completely what counts as a real run, and what a refusal leaves unchanged?
**Created**: 2026-12-30
**Feature**: [spec.md](../spec.md)

The boxes belong to a reader who didn't write the spec. `[x]` means the requirement is written well, not that the code is done.

## Requirement Completeness

- [ ] CHK001 Is every command with a dry run named, with what it does today? [Completeness, Spec §Context]
- [ ] CHK002 Is a run that stopped before its result covered? [Completeness, Spec §FR-001, §Edge Cases]
- [ ] CHK003 Is it stated which commands stay as they are, and why nothing is needed there? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK004 Is "practice record" defined, and what a record without a mark counts as? [Clarity, Spec §Key Entities, §Clarifications]
- [ ] CHK005 Is "unchanged" clear: no file created, changed or deleted? [Clarity, Spec §FR-003]
- [ ] CHK006 Is it clear how the plan of a dry run differs from the plan of a run? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK007 Do FR-002, FR-002a and the scenarios of User Story 2 agree about practice folders? [Consistency, Spec §FR-002, §FR-002a]
- [ ] CHK008 Does the refusal come before every other step that writes into the folder? [Consistency, Spec §FR-003, §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK009 Can each success criterion be decided by comparing bytes and exit codes? [Measurability, Spec §SC-001..SC-004]

## Scenario Coverage

- [ ] CHK010 Is repeating a dry run in its own folder covered for both tools? [Coverage, Spec §User Story 1, §User Story 2]
