# Governance Check Requirements Checklist: MG-2778 macOS deployment target

**Purpose**: Unit tests for the requirements of the two preset checks (planted faults, byte identity, downloads, naming, script policy)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text satisfies the item; it says nothing about implementation progress.

## Requirement Completeness

- [x] CHK001 Is every planted fault named for AC-1 and for AC-2, with the expected outcome for each? [Completeness, Spec §FR-003, SC-002]
- [x] CHK002 Is the MG-983 passed state (key absent) stated as one of the planted copies, as the ledger acceptance asks? [Completeness, Spec §US1]
- [x] CHK003 Are the success and refusal output lines specified so a test can be judged by them? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK004 Is "dotted macOS version" defined precisely (parts, minimum major)? [Clarity, Spec §FR-001]
- [x] CHK005 Is "macOS preset" defined without relying on the preset name? [Clarity, Spec §Clarifications]
- [x] CHK006 Is it stated which preset alone may hold the value? [Clarity, Spec §FR-002]

## Requirement Consistency

- [x] CHK007 Do AC-1 and AC-2 check different properties, so the two tests are not duplicates? [Consistency, Spec §Assumptions]
- [x] CHK008 Is the minimum major 26 consistent with the preset description and with research R2? [Consistency]

## Acceptance Criteria Quality

- [x] CHK009 Are the planted-copy counts measurable (at least 4 and 3)? [Measurability, Spec §SC-002]
- [x] CHK010 Is "no file changed outside the tests, their registration and the folder" verifiable by a diff? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK011 Are inheritance chains, string-or-list `inherits` and invalid JSON addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Is a new Darwin preset outside the `macos-base` chain covered? [Edge Case, Spec §Edge Cases]

## Non-Functional and Constraints

- [x] CHK013 Is Windows byte identity stated as a requirement (no preset, product or CI file changed)? [Non-Functional, Spec §FR-005]
- [x] CHK014 Is it stated that the checks download, configure and build nothing? [Non-Functional, Spec §Edge Cases]
- [x] CHK015 Is the `cmake_minimum_required(VERSION 3.25)` first-line rule stated? [Constraint, Spec §FR-006]
- [x] CHK016 Are the CTest names the ledger's acceptance names (`backlog.r8_505.ac01`, `backlog.r8_505.ac02`)? [Traceability, Spec §US1-US2]
- [x] CHK017 Is it stated that the tests run in the gate's product suite on every platform (no history or full label)? [Assumption, Spec §Assumptions, Plan R4]

## Notes

- Reviewed after generation; `/speckit-implement` reads these markers and does not change them.
