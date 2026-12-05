# Build Requirements Quality Checklist: MG-846 checks batch (UX glossary, trust language, task analysis, journeys, task success)

**Purpose**: Unit tests for the requirements of this batch before the merge gate
**Created**: 2026-12-04
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 - Does every ported check have Given/When/Then scenarios for both its clean-tree verdict and its planted negative cases? [Completeness, Spec §US1, §US2]
- [x] CHK002 - Are all CTest names that change registration listed, including tests beyond the eight named ones (negative tests, the other record tests, the smoke driver)? [Completeness, Spec §Context]
- [x] CHK003 - Is the `ux-trust render` mode covered by a requirement and a scenario, not only `check`? [Completeness, Spec §US1-2, FR-001]
- [x] CHK004 - Are the Python harnesses to fold in named file by file, with what replaces each? [Completeness, Spec §Context, FR-004]
- [x] CHK005 - Are the unreadable-input behaviours (exit 2, or FAIL exit 1 for task success) specified per check? [Completeness, Spec §Edge Cases, §US1-6]

## Requirement Clarity

- [x] CHK006 - Is "same verdict" defined measurably (exit code plus defect lines, digest of sorted lines)? [Clarity, Spec FR-002, FR-005, Key Entities]
- [x] CHK007 - Is "planted case" defined, including where planted trees live during parity runs? [Clarity, Spec Key Entities, Assumptions]
- [x] CHK008 - Are the expected success lines given verbatim so pass expressions are unambiguous? [Clarity, Spec §US1, contracts/subcommands.md]

## Requirement Consistency

- [x] CHK009 - Do the spec's Clarifications (offline, 0 USD) agree with FR-007 and the plan constraints? [Consistency, Spec §Clarifications, FR-007, Plan §Technical Context]
- [x] CHK010 - Is the deletion of `task_analysis_check.py` consistent between the edge case, the assumption and FR-006 given its importer in another batch? [Consistency, Spec §Edge Cases, Assumptions, Plan §Assumptions]
- [x] CHK011 - Is the change to the trust-language generated section (command note) consistent with the parity requirement on the current tree? [Consistency, Spec §Edge Cases, Plan §Design]

## Error and Exit-Code Semantics

- [x] CHK012 - Are the exit codes the framework's existing ones only (0, 1, 2) with no new code introduced? [Consistency, Spec §US1-6, contracts/subcommands.md]
- [x] CHK013 - Is the task-success divergence (unreadable report is exit 1, unknown argument exit 2) stated explicitly? [Clarity, Spec §US1-6, contracts]

## Traceability

- [x] CHK014 - Does every acceptance scenario map to a named CTest and an evidence file under `.autonomy/evidence/MG-846/`? [Traceability, Spec §US1-3, FR-005, FR-006]
- [x] CHK015 - Are the evidence files named (parity.md, parity record json, ctest name lists and diff)? [Traceability, Spec FR-005, FR-006]
- [x] CHK016 - Is the detectable failure ("a verdict differs") tied to a test that fails (batch parity)? [Traceability, Spec §US3-4]

## Constraints

- [x] CHK017 - Are the portability constraints (standard C++20, CMake/CTest, no Windows-only calls, no cmd/powershell, no process start) stated as requirements? [Coverage, Spec FR-007]
- [x] CHK018 - Is the Qt-free / no `src/` change boundary stated? [Coverage, Spec FR-007, Plan §Constitution Check]
- [x] CHK019 - Is the rule that committed evidence carries no home paths, credentials or e-mail addresses stated? [Coverage, Spec FR-008]
- [x] CHK020 - Are known approximations of Python behaviour (Unicode rules, exception texts) recorded as limitations rather than left implicit? [Assumption, Spec §Edge Cases, Plan §Known issues]

## Notes

- `/speckit-implement` reads these markers; it does not change them.
