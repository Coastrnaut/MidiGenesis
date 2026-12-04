# Build Requirements Quality Checklist: mg_repo_check skeleton (MG-836, R6-260)

**Purpose**: Unit tests for the requirements of this feature (build domain set: completeness, clarity, consistency, error and exit-code semantics, traceability, constraints)
**Created**: 2026-12-04
**Audience**: autonomous feature agent and the lead at merge; depth: merge gate; scope: this feature (P2 out-of-scope items excluded)

`[x]` means the reviewer found the requirement-quality criterion met; it does not mean implementation is complete.

## Requirement Completeness

- [x] CHK001 Does every behaviour in the spec (build, helpers, three ports, batch parity, deletion, name preservation) have at least one Given/When/Then scenario? [Completeness, Spec §User Stories 1-3]
- [x] CHK002 Are negative scenarios written for each ported check and for the batch-parity check (planted failures with expected exit code and line)? [Completeness, Spec §US1 AS3-5, §US3 AS2-4]
- [x] CHK003 Are the helper behaviours listed in FR-003 each covered by a helper self-test scenario, including JSON and the file-list fallback walk? [Completeness, Spec §FR-003, §US2]
- [x] CHK004 Are the files to be deleted and the files to be edited for the switch named? [Completeness, Plan §Project Structure]
- [x] CHK005 Is the fate of `scripts/repo_files.py` (named in the brief's file list) stated with a reason? [Completeness, Plan §Known issues]
- [x] CHK006 Is the treatment of the existing negative tests (`governance.active_scope_negative`, `governance.edit_paths_negative`) specified, not only the five named tests? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK007 Is "keeps its verdict" defined measurably (exit code plus defect lines, on the current tree and on every planted case)? [Clarity, Spec §FR-010, §SC-002]
- [x] CHK008 Is "core preset is unaffected" defined in checkable terms? [Clarity, Spec §US1 AS1, Plan §Assumptions]
- [x] CHK009 Is "a test name is lost" defined by a concrete comparison (before/after `ctest -N` name list) with the allowed additions named? [Clarity, Spec §FR-012]
- [x] CHK010 Are the file-list source and the fallback walk rules (pruned folders) stated precisely? [Clarity, Spec §FR-003, Plan §Design]
- [x] CHK011 Are the line-splitting and suffix rules that line numbers depend on specified? [Clarity, Plan §Design, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK012 Do the requirements agree with Clarifications Q1-Q3 (only mg_core and the standard library; git run by the CTest driver; offline)? [Consistency, Spec §Clarifications, §FR-002]
- [x] CHK013 Do plan Assumptions (counts may differ between walk and git list) agree with the parity definition (verdicts and defect lines only)? [Consistency, Plan §Assumptions, Spec §FR-010]
- [x] CHK014 Is the `mg_add_repo_check` signature consistent between spec, plan and contract (including any added option)? [Consistency, Spec §FR-009, Contract]
- [x] CHK015 Is the term-list single source consistent across spec FR-005, plan and research? [Consistency]

## Error and Exit-Code Semantics

- [x] CHK016 Are exit codes 0/1/2 defined for the program and is it stated how CTest sees them through the driver? [Clarity, Spec §Exit codes, Research R3]
- [x] CHK017 Are error cases (unreadable file, malformed JSON, unknown subcommand, duplicate subcommand) mapped to exit codes? [Coverage, Spec §Edge Cases, Data model]
- [x] CHK018 Are the success and defect line formats for every subcommand and pass expression specified? [Completeness, Contract]

## Traceability

- [x] CHK019 Does every acceptance scenario map to a named CTest test? [Traceability, Spec §US1-3, Contract]
- [x] CHK020 Are the evidence files named (parity.md, ctest-names.diff) and tied to requirements? [Traceability, Spec §FR-010, §FR-012]
- [x] CHK021 Is the committed parity-record format defined well enough for later batches to write one? [Traceability, Data model]

## Constraints

- [x] CHK022 Is the portable rule (no Windows-only headers or calls, no process start, no `cmd`/`powershell` in tool CMake) stated as a requirement with a measurable criterion? [Constraint, Spec §FR-002, §SC-005]
- [x] CHK023 Are Qt-free, offline, no-download and no-credential constraints stated? [Constraint, Spec §FR-001/002, §Clarifications]
- [x] CHK024 Is the no-`src/`-change boundary stated? [Constraint, Plan §Technical Context]
- [x] CHK025 Is the rule for future checks (subcommand, not new `scripts/*.py`; `scripts/r6/**` exception) recorded? [Constraint, Spec §FR-014]

## Notes

- /speckit-implement reads checklist state; it does not change markers.
