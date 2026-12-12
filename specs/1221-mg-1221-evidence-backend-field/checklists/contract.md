# Contract Requirements Checklist: Evidence backend field (MG-1221)

**Purpose**: Unit tests for the requirements of the cell record contract and the backend-fields check
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are the fields required of every cell, whatever its backend, listed with their types and ranges? [Completeness, Spec §FR-002]
- [x] CHK002 - Are the CLI-only fields listed, each tied to the owner ruling or research item it comes from? [Traceability, Spec §FR-003]
- [x] CHK003 - Is every research v2 isolation item named as its own field, so a missing item can be named? [Completeness, Spec §FR-004]
- [x] CHK004 - Is the minimum cannot-match list named item by item? [Completeness, Spec §FR-005]
- [x] CHK005 - Is the content of the success report specified, including order and counts? [Completeness, Spec §FR-009]

## Requirement Clarity

- [x] CHK006 - Is each refusal given its own typed code, and is the code table in one place? [Clarity, contracts/cell-backend.md]
- [x] CHK007 - Is "secret-like field name" defined by an exact list rather than an open adjective? [Clarity, Spec Edge Cases]
- [x] CHK008 - Is "under out/" defined precisely (relative path, prefix) for transcript paths? [Clarity, Spec §FR-007]

## Requirement Consistency

- [x] CHK009 - Is `turns_counted_by` consistent with MG-1212 FR-004 (values `api`/`cli`, equal to backend)? [Consistency, Spec §FR-002]
- [x] CHK010 - Are the exit codes consistent with the mg_evidence exit table (0, 2, 3, 7)? [Consistency, contracts]
- [x] CHK011 - Do the Clarifications (first-defect refusal, extra fields ignored) agree with FR-008 and the contract text? [Consistency]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are empty input, non-object lines, duplicates and out-of-range budgets each covered? [Coverage, Spec Edge Cases]
- [x] CHK013 - Is the treatment of `cli_version: not_reported` defined for mock and non-mock cells? [Edge Case, Spec Edge Cases]
- [x] CHK014 - Is an API cell carrying CLI-only fields covered as a refusal? [Coverage, Spec §FR-006]

## Non-Functional (privacy, determinism, offline)

- [x] CHK015 - Is it stated that no credential file, environment variable or other file is read and no program or network is used (Q6)? [Security, Spec §FR-010]
- [x] CHK016 - Is it stated that transcripts are never opened, only their hash and path checked (Q7)? [Privacy, Spec §FR-007]
- [x] CHK017 - Is byte-identical output for identical input stated and measurable? [Measurability, Spec §SC-003]
- [x] CHK018 - Is it stated that a refusal writes no report? [Clarity, Spec §FR-008]

## Dependencies and Assumptions

- [x] CHK019 - Are the producers (MG-1215..1219 cells, MG-1220 switch records) and the pre-MG-1215 fixture approach stated? [Dependency, Spec Assumptions]
- [x] CHK020 - Is the decision not to change evidence.py stated with its reason? [Assumption, Spec Assumptions]
- [x] CHK021 - Are all test fixtures required to be synthetic and labelled `mock: true`? [Assumption, Spec §FR-012]

## Notes

- `/speckit-implement` reads these markers; it does not change them.
