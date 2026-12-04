# Build Requirements Quality Checklist: Independent oracles in C++, part 2

**Purpose**: Unit tests for the requirements of MG-861 (build domain set) before tasks and implementation
**Created**: 2026-12-04
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)
**Audience / depth**: autonomous feature agent and the lead at merge; merge gate

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the
implementation is done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [ ] CHK001 - Does every user story have Given/When/Then acceptance scenarios, including at least one negative case? [Completeness, Spec §User Stories 1-4]
- [ ] CHK002 - Is every one of the eleven switched CTest names listed explicitly in the requirements? [Completeness, Spec §US1]
- [ ] CHK003 - Are the checks of each of the five oracles enumerated so that "every check of the Python oracle" is bounded? [Completeness, Spec §FR-001..FR-005]
- [ ] CHK004 - Are the planted negative cases of each oracle (tampered exports, corrupt files, mutated tempo values, refused documents, tampered feed and bundle) named in the requirements? [Completeness, Spec §US1, §US3, §SC-002]
- [ ] CHK005 - Is the fate of each of the two Python harnesses (fold-in target and test name) specified? [Completeness, Spec §FR-006]
- [ ] CHK006 - Is the treatment of `smf_reader_independent.py`, still imported by the DAW comparers, documented with its end condition? [Completeness, Spec §Assumptions, Plan §A1]

## Requirement Clarity

- [ ] CHK007 - Is "identical results" defined in measurable terms (exit code and summary or defect lines per case)? [Clarity, Spec §US1-2, §FR-009]
- [ ] CHK008 - Are numeric tolerances stated for every compared quantity (1e-6 durations, 1e-9 energy, 0.01 BPM, 1 ms WAV, zero for feed)? [Clarity, Spec §FR-001..FR-005]
- [ ] CHK009 - Is the "parity record" defined with its path and content? [Clarity, Spec §Key Entities, §FR-009]
- [ ] CHK010 - Are the success criteria countable (11 checks, planted-case counts, 1 added name, 6 deleted files)? [Measurability, Spec §SC-001..SC-005]
- [ ] CHK011 - Is the term "independent" defined by observable rules (no product library, include directory, header or copied code)? [Clarity, Spec §FR-007]

## Requirement Consistency

- [ ] CHK012 - Do the spec's requirements agree with the Clarification (offline, zero connections, 0 USD)? [Consistency, Spec §Clarifications, §FR-010]
- [ ] CHK013 - Are the plan Assumptions (single strict reader, interpreter-message differences, shape-only parity for product exports) consistent with the spec's "identical results" requirement? [Consistency, Plan §A2, §A3, §A6, Spec §FR-009]
- [ ] CHK014 - Is the count of deleted files consistent between spec, plan and success criteria (4 oracles + 2 harnesses; the SMF reader kept)? [Consistency, Spec §US4, §SC-004, Plan §D8]
- [ ] CHK015 - Do the pass lines named in the spec match the existing CTest pass expressions that must stay unchanged? [Consistency, Spec §US1, Plan §D8]

## Error and Exit-Code Semantics

- [ ] CHK016 - Are the exit codes of every oracle program defined (0 agreement, 1 mismatch or failure, 2 usage) and stated to add no new product diagnostic code? [Clarity, Spec §FR-011, §FR-010]
- [ ] CHK017 - Is the behaviour on unreadable or missing input specified as a failure that never counts as a pass? [Coverage, Spec §Edge Cases, §FR-011]
- [ ] CHK018 - Is it stated that these oracles are test tooling outside the studio CLI, so the R6-061 `result.outcome` envelope does not apply? [Consistency, Gap]

## Traceability

- [ ] CHK019 - Does every acceptance scenario map to a named test (the 11 oracle tests, `governance.oracle_independence`, `governance.r6_oracle_smf_parity`)? [Traceability, Spec §US1-4]
- [ ] CHK020 - Is every acceptance item tied to an evidence file under `.autonomy/evidence/MG-861/` (parity.md, CTest name diff, test logs)? [Traceability, Spec §FR-009, Plan §Files]
- [ ] CHK021 - Is the CTest-name stability requirement measurable with a recorded diff? [Traceability, Spec §US4, §FR-009]

## Edge Case Coverage

- [ ] CHK022 - Are edge cases for SMF structure (SMPTE, running status, data after End Of Track), equal-pitch overlaps, excluded stems, lane shapes and zero-sample audio addressed? [Coverage, Spec §Edge Cases]

## Constraints

- [ ] CHK023 - Are the Qt-free, offline, no-download and portability constraints (no Windows-only calls, no cmd/powershell) stated as requirements? [Constraints, Spec §FR-010]
- [ ] CHK024 - Is it stated that evidence contains no credentials, tokens or private data? [Constraints, Spec §FR-010]
- [ ] CHK025 - Is the no-src/ boundary stated, with the stale product string recorded as a known issue rather than changed? [Constraints, Spec §Assumptions, Plan §Known issues]
