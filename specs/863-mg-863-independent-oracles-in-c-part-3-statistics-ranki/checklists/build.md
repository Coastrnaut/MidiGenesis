# Build Checklist: Independent oracles in C++, part 3

**Purpose**: Requirement-quality review (build domain set) for MG-863 at the merge gate
**Created**: 2026-12-04
**Feature**: [spec.md](../spec.md)
**Audience/timing**: autonomous feature agent, then the lead at merge. Scope: this feature; out of scope per preamble P2.

Ownership note: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. `/speckit-implement` reads these markers and never changes them.

## Requirement Completeness

- [x] CHK001 - Does every one of the nine oracles have at least one Given/When/Then acceptance scenario? [Completeness, Spec §US1, §US2]
- [x] CHK002 - Are negative scenarios (planted beyond-tolerance defect, missing output) specified for each statistics oracle and for song fit and reference song? [Completeness, Spec §US1-4, §US2-2, §US2-3]
- [x] CHK003 - Is the within-tolerance acceptance case specified so the tolerance is tested from both sides? [Completeness, Spec §US1-5]
- [x] CHK004 - Are the seven existing check names that must keep their names listed explicitly? [Completeness, Spec §FR-005]
- [x] CHK005 - Is the handling of the harness fold-in (none exists) stated with its basis? [Completeness, Spec §Assumptions]
- [x] CHK006 - Is the fate of the two oracles without CTest registration (math, Euclid) specified? [Completeness, Spec §Assumptions, §US2-5]

## Requirement Clarity

- [x] CHK007 - Is "the stated tolerance" quantified per oracle and per value? [Clarity, Spec §FR-002]
- [x] CHK008 - Is "identical results" defined for the dataset-driven oracles (same cases in the same order)? [Clarity, Spec §FR-003]
- [x] CHK009 - Are the terms "oracle", "case plan" and "parity baseline" defined? [Clarity, Spec §Context, §Key Entities]
- [x] CHK010 - Are the success criteria measurable as counts (case counts, name-diff of exactly 1, 0 .py files)? [Measurability, Spec §SC-001..SC-004]

## Requirement Consistency

- [x] CHK011 - Do the Clarifications (offline, 0 USD) agree with FR-010 and the plan's constraints? [Consistency, Spec §Clarifications, §FR-010, Plan §Technical Context]
- [x] CHK012 - Is the test-name stability requirement consistent with adding governance.r6_oracle_stats_parity and with governance.oracle_independence already existing? [Consistency, Spec §FR-009, §SC-003]
- [x] CHK013 - Do the plan Assumptions (fit.py stays, JSON reader shared between oracles) agree with the independence requirement? [Consistency, Spec §FR-004, Plan §Assumptions]
- [x] CHK014 - Is the end state "no .py in tests/oracles" consistent with the parallel MG-861 exception? [Consistency, Spec §US3-4, §FR-009]

## Error and Exit-Code Semantics

- [x] CHK015 - Are oracle exit codes (0, 1, 2) defined, and is it stated that no new product diagnostic codes are added? [Clarity, Spec §FR-005, Contract]
- [x] CHK016 - Is the behaviour when a product step fails or prints unparsable output specified as a failure naming the step? [Coverage, Spec §FR-011, §Edge Cases]

## Traceability

- [x] CHK017 - Does every acceptance scenario map to a named test (switched check, governance.oracle_independence or governance.r6_oracle_stats_parity)? [Traceability, Spec §US1-3, Plan §D3]
- [x] CHK018 - Is the evidence file for parity named (path) and its contents (exit codes, defect lines) specified? [Traceability, Spec §FR-008]
- [x] CHK019 - Is the ctest name-list diff required to be recorded as evidence? [Traceability, Spec §FR-009]

## Constraints

- [x] CHK020 - Are the Qt-free, offline, no-download and no-src-change constraints stated? [Constraints, Spec §FR-010]
- [x] CHK021 - Is the portable rule (standard C++20, CMake/CTest only, no Windows-only calls, no cmd/powershell) stated? [Constraints, Spec §FR-010]
- [x] CHK022 - Is it required that evidence holds no credentials or private data? [Constraints, Spec §FR-010]
- [x] CHK023 - Is the "deleted in the same commit as the registration switch" rule stated? [Constraints, Spec §FR-008]

## Edge Case Coverage

- [x] CHK024 - Are statistical edge cases (all-zero differences, "na" p-values, constant vectors, fewer than 3 values, too few pairable units, insufficient calibration targets, unknown ranking values) addressed? [Edge Case, Spec §Edge Cases]

## Notes

- Items are evaluated in the step 4.1 review against spec.md, plan.md and contracts/.
