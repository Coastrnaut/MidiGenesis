# Build Requirements Quality Checklist: Checks batch: round 4 and 5 doc checks (panel reference, A/B guides, journeys, accessibility gate)

**Purpose**: Merge-gate review of the requirements quality of MG-855 (R6-279) for the autonomous feature agent and the lead
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/cli.md](../contracts/cli.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. `/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [ ] CHK001 - Does every behaviour of the five checks (live check, generator `--write`, self-test, missing input) have Given/When/Then scenarios? [Completeness, Spec §US1-§US2]
- [ ] CHK002 - Are negative scenarios specified for each of the five checks, naming the planted defect classes or mutations? [Completeness, Spec §US2]
- [ ] CHK003 - Is the full set of files to delete (five scripts and the harness) enumerated? [Completeness, Spec §SC-003, Plan §Files]
- [ ] CHK004 - Are the CTest names, commands and pass expressions of every registration listed? [Completeness, Plan §Registrations]
- [ ] CHK005 - Is the byte-for-byte requirement for the two generated documents stated, including the LF rule of the panel reference? [Completeness, Spec §Context, US1-6, SC-003]

## Requirement Clarity

- [ ] CHK006 - Is "unchanged verdict" defined measurably (exit code, defect lines, defect count, digest)? [Clarity, Spec §FR-002, Key Entities]
- [ ] CHK007 - Is "defect line" distinguished from summary or pass lines for the parity comparison? [Clarity, Plan §Parity runner]
- [ ] CHK008 - Are "planted case" and "parity record" defined? [Clarity, Spec §Key Entities]
- [ ] CHK009 - Are success criteria quantified (9 of 9 named tests, 100% parity cases, 0 name differences, 0 of 6 files, 0 changed bytes)? [Measurability, Spec §SC-001..003]

## Requirement Consistency

- [ ] CHK010 - Do the spec's CTest names agree with the plan's registration table and the prompt's nine named tests? [Consistency, Spec §Context, Plan §Registrations]
- [ ] CHK011 - Do the Clarifications (offline, 0 USD) agree with FR-007 and the plan's constraints? [Consistency, Spec §Clarifications, FR-007]
- [ ] CHK012 - Are the spec Assumptions (generator header lines kept, `--root` for the A/B checks, historical docs untouched) consistent with plan Assumptions A1 and A4? [Consistency]

## Error and Exit-Code Semantics

- [ ] CHK013 - Are exit codes specified per subcommand with their output lines, without introducing new codes? [Clarity, Contracts §cli.md, Spec §FR-002]
- [ ] CHK014 - Is the behaviour for missing or unreadable inputs specified for each check that had one? [Edge Case, Spec §US1-7, Edge Cases, Plan §A5]
- [ ] CHK015 - Is the refused `--write` on an input defect specified (exit code, document unchanged)? [Edge Case, Spec §US1-6]

## Traceability

- [ ] CHK016 - Does every acceptance scenario map to a named CTest and an evidence file? [Traceability, Spec §Traceability]
- [ ] CHK017 - Are all evidence files named with their location under .autonomy/evidence/MG-855/? [Traceability, Spec §Traceability, US3-2]

## Constraints

- [ ] CHK018 - Are the portable-tooling constraints (standard C++20, CMake/CTest only, no Windows-only calls, no cmd/powershell) stated as requirements? [Constraint, Spec §FR-007]
- [ ] CHK019 - Are Qt-free, offline and no-download constraints stated? [Constraint, Spec §FR-007]
- [ ] CHK020 - Is privacy of evidence (no user home paths, credentials or e-mail addresses) required? [Constraint, Spec §FR-007]
- [ ] CHK021 - Is the boundary (no src/ change; historical and research-owned docs untouched) stated? [Constraint, Plan §Assumptions A4, Spec §Assumptions]

## Dependencies and Assumptions

- [ ] CHK022 - Is the dependency on the MG-836 framework and the earlier batches' helpers documented? [Dependency, Plan §Technical Context]
- [ ] CHK023 - Is the source of the copied claim patterns documented so drift can be detected? [Assumption, Plan §A3]

## Notes

- Domain set: build (completeness, clarity, consistency, error/exit semantics, traceability, constraints).
