# Build Requirements Quality Checklist: Checks batch: UX baseline, wireframes and design tokens

**Purpose**: Merge-gate review of the requirement quality of MG-845 (R6-269), build domain set
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

**Note**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Completeness

- [ ] CHK001 - Does every user story carry Given/When/Then acceptance scenarios, including the negative cases of the failure line ("a verdict differs")? [Completeness, Spec §User Stories]
- [ ] CHK002 - Are all seven affected CTest registrations named, including the harness-driven `core.pianoroll_palette_oracle`? [Completeness, Spec §FR-003]
- [ ] CHK003 - Are all seven files to be deleted (three scripts, four harnesses) listed explicitly? [Completeness, Spec §FR-008]
- [ ] CHK004 - Is every planted defect class of each former harness enumerated so none can be dropped silently? [Completeness, Spec §US2]
- [ ] CHK005 - Are the generator operations (report, render, write) covered by requirements, not only the check operations? [Completeness, Spec §FR-001]
- [ ] CHK006 - Are documentation updates for references to the deleted scripts required? [Completeness, Spec §FR-011]

## Clarity

- [ ] CHK007 - Is "same verdict" defined measurably (exit code, defect lines with named prefixes, summary line)? [Clarity, Spec §FR-002, Plan §Assumptions]
- [ ] CHK008 - Are the success criteria quantified (4 named tests, 0 differing verdicts, 0 listed files, 0 name differences)? [Clarity, Spec §SC-001..SC-004]
- [ ] CHK009 - Is "planted case" defined, with where planted trees live (temporary copies, never committed)? [Clarity, Spec §Key Entities]
- [ ] CHK010 - Is the oracle tolerance stated numerically (1e-9) and the independence requirement explicit? [Clarity, Spec §FR-005]

## Consistency

- [ ] CHK011 - Do the requirements agree with the Clarification (offline only, 0 USD) and is it reflected in an FR? [Consistency, Spec §Clarifications, §FR-012]
- [ ] CHK012 - Is the choice of `--self-test` negatives consistent with FR-009 (identical `ctest -N`) and stated as an assumption in both spec and plan? [Consistency, Spec §Assumptions, Plan §Assumptions]
- [ ] CHK013 - Is the order "parity run, then switch-and-delete commit, then wording regeneration" consistent between spec edge cases, FR-007/FR-008 and the plan? [Consistency, Plan §Generated documents]

## Error and exit-code semantics

- [ ] CHK014 - Are exit codes 0/1/2 specified for every subcommand, with no new codes introduced? [Error semantics, Spec §FR-002, Contract cli.md]
- [ ] CHK015 - Are tool failure, tool timeout and slow rerun (over 120 s) outcomes specified with their defect wording? [Error semantics, Spec §Edge Cases]
- [ ] CHK016 - Is the treatment of unreadable input (exit 2, message text not part of the verdict) stated? [Error semantics, Spec §Edge Cases, Plan §Assumptions]

## Traceability

- [ ] CHK017 - Does each acceptance scenario map to a named CTest test? [Traceability, Spec §User Stories, Plan §CTest registrations]
- [ ] CHK018 - Are the evidence files named (parity.md, parity record r6-269.json, ctest name diff)? [Traceability, Spec §FR-007, §FR-009]

## Constraints

- [ ] CHK019 - Are the portability constraints (standard C++20 plus CMake/CTest, no Windows-only calls, no cmd/powershell) stated as requirements? [Constraints, Spec §FR-010]
- [ ] CHK020 - Are Qt-free, offline, no-download and no-`src/`-change constraints stated? [Constraints, Spec §FR-010, §FR-012]
- [ ] CHK021 - Is it stated that the checker starts no process and that program runs go through CMake drivers? [Constraints, Spec §FR-006]
- [ ] CHK022 - Is it stated that no credentials or personal paths enter evidence (the baseline leak rule keeps applying)? [Constraints, Gap]

## Notes

- `/speckit-implement` reads these markers; it does not change them.
