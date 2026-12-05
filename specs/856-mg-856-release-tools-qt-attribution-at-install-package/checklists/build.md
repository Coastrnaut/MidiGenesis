# Build Requirements Quality Checklist: Release tools in portable C++ (MG-856, R6-281)

**Purpose**: Merge-gate review of the requirements quality (completeness, clarity, consistency, exit codes, traceability, constraints)
**Created**: 2026-12-04
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the implementation is done.

## Requirement Completeness

- [ ] CHK001 Does every user story have Given/When/Then acceptance scenarios, including negative cases? [Completeness, Spec §User Stories 1-3]
- [ ] CHK002 Are the refusal cases of each former harness (Qt attribution, SBOM, distribution, package check) enumerated in requirements? [Completeness, Spec §US2 AS2, FR-003..FR-006]
- [ ] CHK003 Is the behaviour defined when the Qt documentation folder or the C++ tool is missing at install time? [Edge Case, Spec §Edge Cases]
- [ ] CHK004 Are ZIP safety and clean-PATH launch requirements stated for the package check? [Completeness, Spec §US3, FR-005]
- [ ] CHK005 Are all callers of the replaced files (gate steps, release regression, evidence report) covered by a requirement or plan item? [Completeness, Plan §CMake drivers]

## Requirement Clarity

- [ ] CHK006 Is "byte-identical" bound to defined inputs (same install tree, same documentation, same creation timestamp, same argument string)? [Clarity, Spec §FR-002, FR-004, FR-005]
- [ ] CHK007 Is "same defect wording" defined, with any allowed wording deviation named explicitly? [Clarity, Plan §Assumptions]
- [ ] CHK008 Are the outputs to compare (attribution page, SBOM, package report) named precisely in the success criteria? [Clarity, Spec §SC-001]
- [ ] CHK009 Is "Python removed from PATH" defined operationally for the test? [Clarity, Spec §FR-008, Plan §Tests]

## Requirement Consistency

- [ ] CHK010 Do the requirements agree with the Clarifications (OD-3 documentation still required; offline, 0 USD)? [Consistency, Spec §Clarifications, Assumptions]
- [ ] CHK011 Do the plan Assumptions (planted cases in self-tests, developer-path markers, wording hints) agree with FR-005, FR-007 and FR-009? [Consistency, Plan §Assumptions]
- [ ] CHK012 Are the five named tests the same in spec, plan and prompt? [Consistency, Plan §Tests]

## Error and Exit-Code Semantics

- [ ] CHK013 Are exit codes 0/1/2 defined for every subcommand, with no new codes? [Clarity, Contracts §cli.md, Spec §FR-006]
- [ ] CHK014 Is install failure behaviour (FATAL_ERROR, nothing written) specified for an unmapped Qt file? [Completeness, Spec §US1 AS2, FR-002]
- [ ] CHK015 Is the treatment of unreadable-input error texts (exit code kept, message not byte-identical) documented? [Clarity, Plan §Assumptions]

## Traceability

- [ ] CHK016 Does every acceptance scenario map to a named test (governance.qt_attribution, governance.sbom, governance.distribution, governance.r6_install_without_python, governance.r6_repo_check_batch_parity)? [Traceability, Plan §Tests]
- [ ] CHK017 Are evidence files named (parity.md, parity record, ctest name lists, byte-comparison log)? [Traceability, Spec §SC-001, FR-009, Plan §Parity procedure]
- [ ] CHK018 Is each replaced file traced to its replacement and its deletion commit rule? [Traceability, Plan §Summary, FR-009]

## Constraints

- [ ] CHK019 Are the portable rule (standard C++20, CMake/CTest, no windows.h/Win32/cmd/powershell) and the Qt-free rule stated? [Constraint, Spec §FR-010]
- [ ] CHK020 Are offline/no-download and release-hold (no tag, upload, publication) constraints stated? [Constraint, Spec §FR-010, Assumptions]
- [ ] CHK021 Is it stated that no credentials or user home paths appear in evidence or repository files? [Constraint, Gap]
- [ ] CHK022 Is license-text completeness (Qt, FFmpeg, VC++ runtime under OD-2, MIT) stated as a non-weakening requirement? [Constraint, Spec §US2]

## Notes

- `/speckit-implement` reads checklist state; reviewer ticks after S4.1.
