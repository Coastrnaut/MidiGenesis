# Build Requirements Quality Checklist: Fault locator and failure taxonomy

**Purpose**: Validate that the MG-763 requirements for the taxonomy, the locator, process classification and counts are complete, clear and testable before tasks and implementation
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/failure-taxonomy.md](../contracts/failure-taxonomy.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean implementation is complete.

## Requirement Completeness

- [x] CHK001 - Is every taxonomy code listed with family, location kind and repair target? [Completeness, Spec §FR-001, §FR-002, Contract]
- [x] CHK002 - Does every seeded-fault class (5) have Given/When/Then with its expected code and location? [Completeness, Spec §US1]
- [x] CHK003 - Does every process fault named in the ledger scope (9) map to one code and one scripted scenario? [Completeness, Spec §US2, §FR-005]
- [x] CHK004 - Are negative scenarios included (unfaulted song, unknown failure, planted rename)? [Coverage, Spec §US1-6, §US2-3, §US3-2]

## Requirement Clarity

- [x] CHK005 - Is "exact match on the answer key" defined field by field (code, track, first and last bar, section)? [Clarity, Spec §FR-003, Plan §Assumptions]
- [x] CHK006 - Is the repair order defined without ties (hard first, bar, track, code)? [Clarity, Spec §FR-004]
- [x] CHK007 - Is "frozen" defined as a measurable condition (version string plus hash of the canonical table)? [Clarity, Spec §FR-008]

## Requirement Consistency

- [x] CHK008 - Do the code count and names agree between spec FR-001, plan and contract (24 codes)? [Consistency]
- [x] CHK009 - Do the clarifications (freeze, several faults, R6-036 role, offline) agree with the FRs? [Consistency, Spec §Clarifications]
- [x] CHK010 - Is the seam rule (classified, never repaired, held-out guard) consistent between spec edge cases, plan and contract? [Consistency, Contract, Plan §Constraints]

## Error and Exit-Code Semantics

- [x] CHK011 - Does the feature avoid new CLI exit codes and keep verdicts in data (codes are counts, not process exits)? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality and Traceability

- [x] CHK012 - Is each success criterion a count or exact match that can be computed (120 pairs, 9/9, 1/1, sums)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK013 - Does each acceptance scenario map to one of the two named tests and the evidence (ctest log) named? [Traceability, Spec §SC-005, Quickstart]

## Edge Cases

- [x] CHK014 - Are refused seeded pairs, multiple faults, bar-less brief faults and album faults covered? [Edge Case, Spec §Edge Cases]

## Constraints, Dependencies and Assumptions

- [x] CHK015 - Are Qt-free core, offline, 0 USD and no credentials or transcripts stated? [Non-Functional, Spec §FR-009]
- [x] CHK016 - Are the dependencies (MG-758 interface, MG-681 key, MG-675, MG-695, MG-703, MG-746, MG-759, MG-762) named with what each provides? [Dependency, Plan §Technical Context, Spec §Assumptions]
- [x] CHK017 - Is the wait for MG-703 and MG-746 before implementing the album part stated? [Assumption, Plan §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.

- Review 2026-12-06: CHK011 needed FR-007 to state that faults are data, never an exit code; CHK013 needed the test map in SC-005. All 17 items met after those fixes.
