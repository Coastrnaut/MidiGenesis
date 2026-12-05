# Build Requirements Quality Checklist: Checks batch: handoffs and the evaluation protocol

**Purpose**: Merge-gate review of the requirements quality of MG-851 (R6-275) for the autonomous feature agent and the lead
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/cli.md](../contracts/cli.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. `/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [ ] CHK001 - Does every behaviour of the three checks (live check, ledger override, self-test, missing input) have Given/When/Then scenarios? [Completeness, Spec §US1-§US2]
- [ ] CHK002 - Are negative scenarios specified for each of the three checks, naming the planted defect classes? [Completeness, Spec §US2]
- [ ] CHK003 - Are the tests outside the batch that depend on the deleted scripts identified, with a requirement that they keep their names and verdicts? [Completeness, Spec §US3-4, FR-006]
- [ ] CHK004 - Is the full set of files to delete (scripts and harness) enumerated? [Completeness, Spec §SC-003, Plan §Files]
- [ ] CHK005 - Are the CTest names, commands and pass expressions of every registration listed? [Completeness, Plan §Registrations]

## Requirement Clarity

- [ ] CHK006 - Is "unchanged verdict" defined measurably (exit code, defect lines, defect count, digest)? [Clarity, Spec §FR-002, Key Entities]
- [ ] CHK007 - Is "defect line" distinguished from summary or pass lines for the parity comparison? [Clarity, Plan §Parity runner]
- [ ] CHK008 - Are "planted case" and "parity record" defined? [Clarity, Spec §Key Entities]
- [ ] CHK009 - Are success criteria quantified (6 of 6 named tests, 100% parity cases, 0 name differences, 0 of 4 files)? [Measurability, Spec §SC-001..003]

## Requirement Consistency

- [ ] CHK010 - Do the spec's CTest names agree with the plan's registration table and the prompt's six named tests? [Consistency, Spec §Context, Plan §Registrations]
- [ ] CHK011 - Do the Clarifications (offline, 0 USD) agree with FR-007 and the plan's constraints? [Consistency, Spec §Clarifications, FR-007]
- [ ] CHK012 - Are the spec Assumptions (copied constants, historical docs untouched) consistent with plan Assumptions A3, A5, A6? [Consistency]

## Error and Exit-Code Semantics

- [ ] CHK013 - Are exit codes 0/1/2 specified per subcommand with their output lines, without introducing new codes? [Clarity, Contracts §cli.md, Spec §FR-002]
- [ ] CHK014 - Is the behaviour for missing or unreadable inputs specified for each check? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 - Is the not-checked case (ledger without the round5 block) specified as a pass with its own line? [Edge Case, Spec §Edge Cases]

## Traceability

- [ ] CHK016 - Does every acceptance scenario map to a named CTest and an evidence file? [Traceability, Spec §Traceability]
- [ ] CHK017 - Are all evidence files named with their location under .autonomy/evidence/MG-851/? [Traceability, Spec §Traceability, US3-2]

## Constraints

- [ ] CHK018 - Are the portable-tooling constraints (standard C++20, CMake/CTest only, no Windows-only calls, no cmd/powershell) stated as requirements? [Constraint, Spec §FR-007]
- [ ] CHK019 - Are Qt-free, offline and no-download constraints stated? [Constraint, Spec §FR-007]
- [ ] CHK020 - Is privacy of evidence (no user home paths, credentials or e-mail addresses) required? [Constraint, Spec §FR-007]
- [ ] CHK021 - Is the boundary (no src/ change; research-owned docs untouched) stated? [Constraint, Plan §Assumptions A5, Spec §Assumptions]

## Dependencies and Assumptions

- [ ] CHK022 - Is the dependency on the MG-836 framework and the earlier batches' helpers documented? [Dependency, Plan §Technical Context]
- [ ] CHK023 - Is the source of each copied constant documented so drift can be detected? [Assumption, Spec §Assumptions, Plan §Design]

## Notes

- Domain set: build (completeness, clarity, consistency, error/exit semantics, traceability, constraints).
