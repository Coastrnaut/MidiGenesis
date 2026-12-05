# Build Requirements Quality Checklist: MG-862 (R6-280) checks batch

**Purpose**: Merge-gate review of the requirements quality of the checks batch (metric validity table, role toolsets doc, DAW report comparers)
**Created**: 2026-12-04
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts](../contracts/repo-check-subcommands.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the work is done.

## Completeness

- [ ] CHK001 Does every user story carry Given/When/Then acceptance scenarios? [Completeness, Spec §User Scenarios]
- [ ] CHK002 Are negative (planted-defect) scenarios specified for each of the four checks? [Completeness, Spec §US1 AS3-AS6]
- [ ] CHK003 Are byte-identity requirements specified for every generated file (table, document, comparison records)? [Completeness, Spec §FR-003, §US2]
- [ ] CHK004 Is the deletion of the Python SMF reader module and the update of documents that name removed files required? [Completeness, Spec §FR-008]
- [ ] CHK005 Is the harness fold-in requirement addressed, including the case that no harness exists? [Completeness, Spec §Assumptions, Plan §A2]

## Clarity

- [ ] CHK006 Are success criteria measurable (counts of tests, percentage of parity cases, bytes differing, files listed)? [Clarity, Spec §SC-001..SC-005]
- [ ] CHK007 Is "defect lines" defined for the parity comparison of each check? [Clarity, Plan §Parity before deletion]
- [ ] CHK008 Are the subcommand names, arguments and success lines stated unambiguously? [Clarity, Contracts]
- [ ] CHK009 Is "pending" for an Ableton run without reports defined so it cannot be read as agreement? [Clarity, Spec §Context, §US1 AS6]

## Consistency

- [ ] CHK010 Do the requirements agree with the Clarifications (offline, 0 USD) and plan Assumptions A1-A6? [Consistency, Spec §FR-011, Plan §Assumptions]
- [ ] CHK011 Are the CTest names identical across spec, plan, contracts and the prompt's test list? [Consistency]
- [ ] CHK012 Is the independent-SMF-reader requirement consistent between spec FR-005 and plan design R2? [Consistency]

## Error and exit-code semantics

- [ ] CHK013 Are exit codes 0/1/2 defined for every subcommand and matched to the Python originals? [Spec §FR-002, Contracts]
- [ ] CHK014 Is the failure behaviour specified when the role tool table cannot be produced? [Edge Case, Spec §Edge Cases, Plan §Registrations]
- [ ] CHK015 Is the behaviour for missing inputs, reports, records or run directories specified? [Edge Case, Spec §Edge Cases]

## Traceability

- [ ] CHK016 Does every acceptance scenario map to a named test and an evidence file? [Traceability, Spec §US1-US3, Plan §Parity, Quickstart]
- [ ] CHK017 Are evidence files named (parity.md, the parity record, the ctest name diff)? [Traceability, Spec §FR-007, Plan §Test names]

## Constraints

- [ ] CHK018 Are the portable rule (standard C++20, CMake/CTest, no Windows-only calls, no cmd/powershell) and Qt-free core stated? [Spec §FR-009, §FR-011, Plan §Constraints]
- [ ] CHK019 Are offline default, privacy and "no credentials in evidence" covered? [Spec §FR-011]
- [ ] CHK020 Is it stated that no test name is added or removed (self-tests run under an existing test)? [Spec §FR-006, §FR-010]
