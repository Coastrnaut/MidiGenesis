# Build Requirements Quality Checklist: MG-849 user-guide checks batch

**Purpose**: Merge-gate review of the requirements quality (completeness, clarity, consistency, error semantics,
traceability, constraints) for the port of the four guide checks.
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Does every ported check have Given/When/Then scenarios for both its passing run and its planted negatives? [Completeness, Spec §US1, §US2]
- [ ] CHK002 Are all ten preserved CTest names (including `docs.guide_facts_negative`, which is outside the named list) enumerated in the requirements? [Completeness, Spec §FR-004]
- [ ] CHK003 Are the planted defect classes of each check listed by name and count (45, 12, audit-field cases, 11)? [Completeness, Spec §US2]
- [ ] CHK004 Is the treatment of the guides that name the old checker commands specified? [Completeness, Spec §US3-4, §FR-007]
- [ ] CHK005 Is the absence of Python harnesses to fold in stated with its source (inventory column)? [Completeness, Spec §Context]
- [ ] CHK006 Is the PENDING_IDS update required by the prompt addressed (already applied, kept)? [Completeness, Spec §Context, Plan §Design 4]

## Requirement Clarity

- [ ] CHK007 Are the success outputs specified as exact lines with the numbers of the starting tree? [Clarity, Spec §US1]
- [ ] CHK008 Is "identical verdict" defined measurably (exit code, defect count, defect digest)? [Clarity, Spec §US3-1, Plan §Design 6]
- [ ] CHK009 Is "live catalogue" defined (which tools and outputs are read, never a copy)? [Clarity, Spec §Key Entities, Plan §Design 4]
- [ ] CHK010 Are time limits quantified (120 s per tool call, 300 s per test)? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [ ] CHK011 Do FR-001 options agree with the CLI contract and the plan design for every subcommand? [Consistency, Spec §FR-001, contracts/cli.md]
- [ ] CHK012 Do the Clarifications (offline, 0 USD) agree with FR-008 and SC-004? [Consistency, Spec §Clarifications]
- [ ] CHK013 Is the blanket phrase list decision consistent between the spec edge case, plan assumption and research? [Consistency, Spec §Edge Cases, Plan §Assumptions, research R2]
- [ ] CHK014 Is the `--self-test` behaviour of `song-album-guide` consistent between spec (prints the old line) and plan (run mode via the driver)? [Consistency, Plan §Assumptions]

## Error and Exit-Code Semantics

- [ ] CHK015 Are exit codes 0/1/2 defined per subcommand with the conditions for 2 (unreadable guide, unknown guide, missing tool or catalogue, usage)? [Clarity, Spec §FR-002, §Edge Cases]
- [ ] CHK016 Is it stated that no new exit codes or result channels are introduced? [Consistency, Spec §FR-002]

## Traceability

- [ ] CHK017 Does every acceptance scenario map to a named CTest and an evidence file? [Traceability, Spec §Traceability]
- [ ] CHK018 Are the evidence files named with their location and the summary fields (command, exit code, log sha256, revision)? [Traceability, Spec §Traceability]
- [ ] CHK019 Is the before/after `ctest -N` name diff named as evidence? [Traceability, Spec §US3-2]

## Constraints

- [ ] CHK020 Are the portable rule (standard C++20, CMake/CTest, no cmd/powershell/Win32) and the no-process-start rule for C++ stated? [Constraint, Spec §FR-003, §FR-008]
- [ ] CHK021 Are Qt-free, offline and no-download constraints stated? [Constraint, Spec §FR-008]
- [ ] CHK022 Are privacy constraints for evidence (no user home paths, no credentials) stated? [Constraint, Spec §FR-009]
- [ ] CHK023 Is the boundary "no src/ or include/ change" stated with its consequence (the audit header comment stays)? [Constraint, Spec §US3-4, Plan §Assumptions]

## Edge Cases

- [ ] CHK024 Are core-only builds (song and album tests not registered) and missing-input cases covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK025 Is the `--write` path specified as a manual driver run that refuses while other defects exist? [Edge Case, Spec §Edge Cases]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
