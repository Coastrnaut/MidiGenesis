# Build Requirements Quality Checklist: Retire the round 3-5 migration audits and the R1/R2 frozen-history checks

**Purpose**: Merge-gate review of how the MG-867 (R6-291) requirements are written (build domain set)
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Does every user story have Given/When/Then scenarios, including negative cases (missing record, hash mismatch, planted reference, planted audit defect)? [Completeness, Spec §User Stories]
- [ ] CHK002 Are all 17 retired CTest names and all 7 retired scripts enumerated explicitly rather than by category? [Completeness, Spec §FR-001]
- [ ] CHK003 Are the fields of a retired-check record fully listed (name, script, verdict, exit, output sha256, output path, commit, blob)? [Completeness, Spec §FR-002]
- [ ] CHK004 Are the remaining callers of the retired scripts identified with what each keeps or loses? [Completeness, Plan §D5]
- [ ] CHK005 Are the inputs, options and exit codes of the ported Round 6 audit specified? [Completeness, Spec §FR-004, Contracts]

## Requirement Clarity

- [ ] CHK006 Is "verdict" defined measurably (CTest judgement: exit code plus PASS_REGULAR_EXPRESSION when set)? [Clarity, Data model]
- [ ] CHK007 Is "reference to a retired check" defined (script stems and test names as whole words, excluded folders named)? [Clarity, Spec §FR-006]
- [ ] CHK008 Is the `ctest -N` difference quantified (17 removed, 1 added, no other change)? [Clarity, Spec §FR-007, §SC-003]
- [ ] CHK009 Are the success criteria countable (17/17 records, 0 references, 100% parity, three named tests)? [Measurability, Spec §SC]

## Requirement Consistency

- [ ] CHK010 Do the requirements agree with Clarification Q1 (historical records unchanged) and plan Assumption A5? [Consistency, Spec §FR-008]
- [ ] CHK011 Does the summary line of the Round 6 audit stay consistent with its former verdict text (`round6 migration: OK (<state>)`), with the validator change stated? [Consistency, Spec §Edge Cases, Plan §D2]
- [ ] CHK012 Are the test names the same across spec, plan, contracts and quickstart? [Consistency]

## Error and Exit-Code Semantics

- [ ] CHK013 Are exit codes 0/1/2 of both subcommands stated, and is the job-round code 3 kept internal to the driver (no new code reaching CTest)? [Exit codes, Contracts]
- [ ] CHK014 Is the behaviour defined for an unreadable input or an unavailable git revision? [Exception Flow, Spec §US3-3]
- [ ] CHK015 Is the behaviour without the job driver documented (file options; re-gated records)? [Edge Case, Plan §Known issues]

## Traceability

- [ ] CHK016 Does every acceptance scenario map to a named test (governance.r6_retired_checks_recorded, governance.round6_migration, governance.r6_repo_check_batch_parity) or a recorded evidence file? [Traceability]
- [ ] CHK017 Are the evidence files named (retired/*.log, parity.md, ctest name lists and diff, named-test and full-suite logs)? [Traceability, Spec §FR-005, §FR-007]

## Constraints

- [ ] CHK018 Are the Qt-free, offline (zero outbound, 0 USD) and no-product-source constraints stated? [Constraints, Spec §FR-009]
- [ ] CHK019 Is the portable rule (no Windows-only header or call, no cmd/powershell in new code or CMake, no process start in mg_repo_check) stated? [Constraints, Spec §FR-009, Plan §D2]
- [ ] CHK020 Are privacy rules for evidence stated (home paths redacted before hashing, no credentials)? [Privacy, Spec §Edge Cases]

## Notes

- Generated for the merge gate; items are evaluated in the S4.1 review.
