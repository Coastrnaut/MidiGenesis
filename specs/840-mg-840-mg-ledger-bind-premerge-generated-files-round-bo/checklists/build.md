# Build Requirements Quality Checklist: MG-840 mg_ledger bind, premerge, generated files, round bootstrap and the cutover

**Purpose**: Unit tests for the requirements of MG-840 (domain set: build) at merge-gate depth
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the
implementation is done. `/speckit-implement` reads these markers and never changes them.

## Completeness

- [x] CHK001 Does every user story have Given/When/Then acceptance scenarios, including at least one negative case? [Completeness, Spec §User Stories 1-5]
- [x] CHK002 Are the options of each new command (bind, premerge check/order/frozen, generated-files, round bootstrap/amend) listed completely? [Completeness, Spec §FR-001..FR-005, contracts/cli.md]
- [x] CHK003 Is the slot hook argument form for premerge stated exactly? [Completeness, Spec §FR-003]
- [x] CHK004 Are the files that are deleted and the files that are kept (with reasons) both specified? [Completeness, Spec §FR-009, Plan §Assumptions A1-A3]
- [x] CHK005 Are the doc files and the exact lines that change in the cutover named? [Completeness, Spec §FR-010, Plan §Cutover]

## Clarity

- [x] CHK006 Is "byte-identical" defined, including what is masked (elapsed seconds) and what is compared (exit code, stdout, written files)? [Clarity, Spec §FR-002, §SC-001]
- [x] CHK007 Is the 10 s premerge limit tied to a defined input ("clean branch of this repository")? [Clarity, Spec §FR-003, §SC-003]
- [x] CHK008 Are "CLAUDE.md's ledger lines" identified precisely enough to test SC-004? [Clarity, Spec §FR-010]
- [x] CHK009 Is "on copies" defined so no test can write the live ledger, real reports or real specs? [Clarity, Spec §FR-006]

## Consistency

- [x] CHK010 Do the requirements agree with the Clarifications (CLAUDE.md command names only; gate pinning; offline 0 USD)? [Consistency, Spec §Clarifications]
- [x] CHK011 Does the deletion rule in FR-009 agree with plan Assumptions A1-A3 (kept files) and with the prompt's cutover wording? [Consistency, Spec §FR-009, Plan §Assumptions]
- [x] CHK012 Is the test-name rule (only governance.r6_ledger_cpp_bind_diff added) consistent with the tests table in the plan? [Consistency, Spec §FR-008, Plan §Tests]

## Error and exit-code semantics

- [x] CHK013 Are exit codes specified for every command, using the existing codes of the Python tools and no new codes? [Spec §FR-002, contracts/cli.md]
- [x] CHK014 Are error message prefixes kept as part of the verdict text stated as an explicit rule? [Plan §Assumptions A4]

## Traceability

- [x] CHK015 Does every acceptance scenario map to a named CTest test? [Traceability, Plan §Tests]
- [x] CHK016 Is each evidence file (ledger-diff.md, parity.md, ctest name lists, logs with command, exit code, sha256, revision) named? [Traceability, Plan §Evidence]

## Constraints

- [x] CHK017 Are the portable-code rule (standard C++20, CMake/CTest; no Windows-only headers, Win32, COM, .NET, cmd, powershell) and Qt-free status stated? [Spec §FR-011]
- [x] CHK018 Are offline operation, no provider contact, no credentials in evidence and 0 USD stated? [Spec §FR-011, §Clarifications]
- [x] CHK019 Is the use of Python limited and justified (reference oracle; Spec Kit's own template scripts)? [Plan §Assumptions A6, research.md]

## Notes

- Domain set "build" per preamble S4; GUI accessibility and recorded data are not applicable.
