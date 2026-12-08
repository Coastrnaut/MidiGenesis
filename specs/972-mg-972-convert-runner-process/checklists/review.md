# Requirements Review Checklist: Convert the runner and process harnesses (MG-972)

**Purpose**: Unit tests for the requirements of the conversion (T1/T2 equivalence, T4 split, evidence, input limits)
**Created**: 2026-12-08
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Is every converted CTest named, with the old harness it replaces? [Completeness, Spec §Clarifications, contracts/registration.md]
- [x] CHK002 Is every retained test named with the in-process use that keeps it Python? [Completeness, Spec §Clarifications]
- [x] CHK003 Are the shared helpers that stay (plant.py, entry_*.py, tmpclean.py) and the reason they stay stated? [Completeness, Spec §Clarifications]
- [x] CHK004 Is the subject of each converted file named? [Completeness, Spec §Assumptions]
- [x] CHK005 Are the evidence files (assertion maps, mutation logs, property snapshots) named with their location? [Completeness, Spec §FR-002, §FR-006, Plan §Project Structure]

## Requirement Clarity

- [x] CHK006 Is "same planted cases" defined in terms of the planted files, overrides and command order? [Clarity, Spec §Clarifications]
- [x] CHK007 Is the replacement of each in-process freeze.py use stated (check, write, frozen read, rules hash)? [Clarity, research.md R3]
- [x] CHK008 Is the pass condition of each CTest stated exactly (OK line or exit code)? [Clarity, Spec §FR-001, §FR-004]

## Requirement Consistency

- [x] CHK009 Do the T4 split in the clarifications and FR-005 (helpers and retained tests unchanged) agree? [Consistency]
- [x] CHK010 Is the Python3_FOUND guard requirement consistent between the assumptions and FR-004? [Consistency]

## Acceptance Criteria Quality

- [x] CHK011 Are the success criteria countable (pass share, disagreements, dropped assertions, removed names)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK012 Does the acceptance regex of the ledger appear with the extra names it does not match (governance.r6_runner, governance.r6_claim_table_rules_frozen)? [Clarity, Spec §SC-001]

## Scenario and Edge Case Coverage

- [x] CHK013 Are failure scenarios covered: mutated subject, read-only cleanup, timeouts, skipped snapshot case, error-mode probe? [Coverage, Spec §Edge Cases]
- [x] CHK014 Is it stated how the mutation run gives both sides the same mutated subject without editing tracked files? [Coverage, Spec §Clarifications]

## Non-Functional, Privacy and Data Limits

- [x] CHK015 Are the input limits stated (planted only, no registered mode on real data, never out/r6-holdout or its backup)? [Coverage, Spec §FR-006]
- [x] CHK016 Is the no-network/no-spend property stated (dry and planted-registered runs only, mock provider only)? [Spec §FR-008, Plan §Constitution Check]
- [x] CHK017 Is the byte-unchanged fixture rule named with the fixture paths? [Clarity, Spec §FR-007]

## Dependencies and Assumptions

- [x] CHK018 Are the dependencies on MG-966 (harness, mutation driver) and the retained runner named? [Dependency, Plan §Technical Context]
