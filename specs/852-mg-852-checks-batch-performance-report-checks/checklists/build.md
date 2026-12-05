# Build Requirements Quality Checklist: Checks batch: performance report checks

**Purpose**: Merge-gate review of the requirements (completeness, clarity, consistency, exit semantics, traceability,
constraints) for MG-852 (R6-276)
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean implementation is
complete. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [ ] CHK001 - Does every behaviour of the spec (recorded reports, fixtures, gate run, gate check, deletion, parity) have Given/When/Then scenarios? [Completeness, Spec §User Scenarios]
- [ ] CHK002 - Are negative scenarios specified for each of the seven subcommands, including unreadable input and a missing report argument? [Completeness, Spec §US2]
- [ ] CHK003 - Are all CTest names of the batch listed, including the smoke tests that are not repo_check registrations? [Completeness, Spec §Context, FR-005]
- [ ] CHK004 - Are all callers of the deleted scripts named, so none is left invoking a deleted file? [Completeness, Spec §FR-008]
- [ ] CHK005 - Is the parity set (which reports, fixtures, modes and run folders) defined? [Completeness, Spec §FR-007, Plan §Design 8]

## Requirement Clarity

- [ ] CHK006 - Is "same verdict" defined measurably (exit code, ERROR lines and their order, pass line)? [Clarity, Spec §FR-002]
- [ ] CHK007 - Are the performance thresholds whose strength must be kept stated with their numeric values? [Clarity, Spec §FR-003]
- [ ] CHK008 - Is "byte-identical" gate output defined with a measurable comparison (sha256)? [Clarity, Spec §SC-005]
- [ ] CHK009 - Is "planted over-budget report" defined with concrete cases? [Clarity, Spec §US2 scenario 4]
- [ ] CHK010 - Are "harnesses" defined for this batch, and is their absence stated? [Clarity, Spec §Context]

## Requirement Consistency

- [ ] CHK011 - Do the requirements agree with the Clarifications (offline, 0 USD)? [Consistency, Spec §Clarifications, FR-009]
- [ ] CHK012 - Are the plan Assumptions (timeouts move to 300 s, smoke tests outside batch parity) consistent with FR-005 "keep pass expression and timeout"? [Consistency, Plan §Assumptions]
- [ ] CHK013 - Is the treatment of Python uncaught exceptions consistent between the spec edge cases and the plan design? [Consistency, Spec §Edge Cases, Plan §Design 4]

## Error and Exit-Code Semantics

- [ ] CHK014 - Are exit codes 0, 1 and 2 specified for every subcommand and mode (including gate run exit 1 for regressions or missing metrics)? [Spec §FR-002, Contract]
- [ ] CHK015 - Is it stated that no new exit codes are introduced? [Gap, Contract]

## Traceability

- [ ] CHK016 - Does every acceptance scenario map to a named CTest or an evidence file? [Traceability, Spec §US1-US3]
- [ ] CHK017 - Are the evidence files (parity.md, the parity record, the ctest name diff, the red log) named? [Traceability, Spec §FR-007, Plan §Design 8-9]
- [ ] CHK018 - Are the five named tests of the R6-276 section listed in the success criteria? [Traceability, Spec §SC-002]

## Constraints

- [ ] CHK019 - Are the Qt-free, offline, portable (no Windows-only calls, no cmd/powershell in new code) constraints stated as requirements? [Constraints, Spec §FR-009]
- [ ] CHK020 - Is the no-home-path / no-credential rule for evidence stated? [Constraints, Spec §FR-010]
- [ ] CHK021 - Is the boundary (no src/ change, historical docs left as written) stated? [Constraints, Spec §Assumptions, Plan §Assumptions]

## Notes

- Domain set: build (preamble S4).
