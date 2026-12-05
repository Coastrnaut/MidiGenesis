# Build Requirements Quality Checklist: Release tools: offline probe, release readiness and the release regression runner

**Purpose**: Merge-gate review of the requirements quality of MG-857 (build domain set)
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the
implementation is complete.

## Requirement Completeness

- [x] CHK001 - Does every user story have Given/When/Then acceptance scenarios, including negative cases? [Completeness, Spec §User Stories]
- [x] CHK002 - Are all CTest names affected by the port listed with their unchanged names? [Completeness, Spec §Context, FR-009]
- [x] CHK003 - Are requirements stated for the consumers of the old readiness module (final reconciliation, ledger extension tests, the no-side-effects test)? [Completeness, Spec §US2 scenario 8, FR-007]
- [x] CHK004 - Are the observer-unavailable behaviour and its exit code specified? [Completeness, Spec §US1 scenario 9, FR-001]
- [x] CHK005 - Are the options of every probe mode that the tests and the runner pass enumerated? [Completeness, Spec §FR-001]
- [x] CHK006 - Are the regression runner's steps, manifest keys and options enumerated? [Completeness, Spec §FR-008]
- [x] CHK007 - Is the documentation update (guides and docs check naming the new command) required? [Completeness, Spec §FR-012]

## Requirement Clarity

- [x] CHK008 - Is "unchanged verdict" defined measurably (exit code plus defect/verdict lines)? [Clarity, Spec §SC-001]
- [x] CHK009 - Is "byte-identical" report output defined for a specific input (the current tree) and specific files? [Clarity, Spec §FR-006, SC-005]
- [x] CHK010 - Is "every planted negative case" bounded by a named list of cases? [Clarity, Spec §US1 scenarios 2-6, US2 scenarios 4-7]
- [x] CHK011 - Are the violation classes of the observer defined without undefined terms? [Clarity, Spec §FR-002]
- [x] CHK012 - Is the parity record's content (fields per case) defined? [Clarity, Spec §Key Entities, Plan §Parity]

## Requirement Consistency

- [x] CHK013 - Do the Clarifications (no connection, offline only) agree with FR-003 (loopback proxy sink) and FR-013? [Consistency, Spec §Clarifications]
- [x] CHK014 - Do plan Assumptions (A1 observer layer, A2 report text, A3 tags) agree with the spec's Assumptions and FRs? [Consistency, Plan §Assumptions]
- [x] CHK015 - Is the deletion requirement (FR-010) consistent with the consumers that imported the old module (FR-007)? [Consistency]
- [x] CHK016 - Is the test-name list unchanged-ness (SC-003) consistent with moving registrations between CMake files? [Consistency, Spec §FR-009]

## Error and Exit-Code Semantics

- [x] CHK017 - Are exit codes 0/1/2 defined for every mode of both subcommands and for the runner? [Exit codes, Contracts §cli.md]
- [x] CHK018 - Are input-error messages and their stream (stderr for readiness) specified? [Exit codes, Spec §US2 scenario 6]
- [x] CHK019 - Does the spec avoid introducing new exit codes beyond the existing 0/1/2 scheme? [Exit codes, Spec §FR-001]

## Traceability

- [x] CHK020 - Does every acceptance scenario map to a named CTest or to a parity case with an evidence file? [Traceability, Spec §SC-001..SC-005]
- [x] CHK021 - Are the evidence files (parity.md, parity record, test logs) named? [Traceability, Spec §FR-011, Plan §Parity]
- [x] CHK022 - Are the four named tests of the feature listed in a success criterion? [Traceability, Spec §SC-002]

## Constraints

- [x] CHK023 - Is the Qt-free, offline, no-download constraint stated for the new code? [Constraints, Spec §FR-013]
- [x] CHK024 - Is the privacy rule (environment values never read out, names only) stated? [Constraints, Spec §FR-003]
- [x] CHK025 - Is the release hold (no tags, releases, publication, downloads) stated? [Constraints, Spec §Context]
- [x] CHK026 - Is any deviation from the portable rule documented with its reason and a reversible decision? [Constraints, Plan §Assumptions A1, Complexity Tracking]
- [x] CHK027 - Is the rule that no credentials or user paths appear in evidence stated? [Constraints, Spec §FR-014]

## Notes

- `/speckit-implement` reads checklist state; it does not change the markers.
