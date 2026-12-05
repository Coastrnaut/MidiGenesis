# Build Requirements Quality Checklist: mg_ledger record, set, extend, wording and lint (MG-838)

**Purpose**: Unit tests for the requirements of MG-838 (domain set: build) before tasks and implementation
**Created**: 2026-12-04
**Feature**: [spec.md](../spec.md)
**Audience / depth**: autonomous feature agent and the lead at merge; merge gate. Out of scope per preamble P2.

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that code is done.

## Requirement Completeness

- [x] CHK001 Does every one of the five commands (record, set, extend, wording, lint) have at least one Given/When/Then success scenario? [Completeness, Spec §US1-US3]
- [x] CHK002 Does every command have negative scenarios (refusal, unknown id, unreadable input) with the expected exit code? [Completeness, Spec §US1-5, §US1-8, §US2-2..5, §US2-7, §US3-4]
- [x] CHK003 Is the refusal of unticked checklist items by `set` specified as a scenario? [Completeness, Spec §US2-3, FR-002]
- [x] CHK004 Are the three R6-250 lint rules (reopen without reason, attempts without a run id, a pass feature whose spec changed) each covered by a scenario? [Completeness, Spec §US3-2, §US3-3]
- [x] CHK005 Is the recorded gate manifest used by the tests identified (which manifest, how it is chosen)? [Completeness, Plan §Data, data-model]
- [x] CHK006 Are the extend paths (manifest check, manifest write, refusal, append, dry run) all specified? [Completeness, Spec §US1-6..8, FR-003]

## Requirement Clarity

- [x] CHK007 Is "byte-identical" defined for written files and "messages equal" defined for stdout (line for line, exit code)? [Clarity, Spec §FR-006, §SC-001]
- [x] CHK008 Is the time format of written timestamps and the test clock that makes them comparable stated? [Clarity, Spec §Edge Cases, FR-007]
- [x] CHK009 Is "planted case" defined (one change to a copy of the real ledger, with expected message and exit code)? [Clarity, Spec §Key Entities, data-model]
- [x] CHK010 Are the success criteria measurable (100% of cases, unchanged live ledger hash, exact test-name set)? [Measurability, Spec §SC-001..004]

## Requirement Consistency

- [x] CHK011 Do the Clarifications (manifest schema unchanged; offline, 0 USD) agree with FR-001 and FR-010? [Consistency, Spec §Clarifications]
- [x] CHK012 Is the line-ending rule consistent between spec Edge Cases, plan Design and MG-837 A1? [Consistency, Plan §Design, §R4]
- [x] CHK013 Do the plan Assumptions (test clock through a wrapper, cut copy for extend, argparse prefixes not reproduced) agree with the spec's requirements and Assumptions? [Consistency, Plan §Assumptions]

## Error and Exit-Code Semantics

- [x] CHK014 Are exit codes 0/1/2 defined per command, including where ledger.py raises and lint's unreadable input? [Clarity, Spec §FR-006, contracts]
- [x] CHK015 Is it stated that no new exit codes or diagnostic codes are introduced (the lint codes are ledger.py's own)? [Consistency, contracts, Spec §US3]
- [x] CHK016 Is it specified that a refused or failed command leaves the ledger unchanged? [Completeness, Spec §FR-006, §US1-5, §US2-2]

## Traceability

- [x] CHK017 Does every acceptance scenario map to a named test (record_diff, set_diff, lint_diff) and to cases in data-model? [Traceability, Spec §US Independent Test, data-model]
- [x] CHK018 Are the evidence files named (ledger-diff.md, parity.md) with their content? [Traceability, Spec §FR-009, Plan §Evidence]

## Constraints

- [x] CHK019 Are the portable C++20/CMake-only rule, the Qt-free and offline constraints and the no-download rule stated as requirements? [Constraints, Spec §FR-010]
- [x] CHK020 Is it required that tests never write the live ledger and that evidence holds no credentials? [Constraints, Spec §SC-003, Edge Cases]
- [x] CHK021 Is it stated that existing CTest names stay unchanged (ctest -N diff recorded)? [Constraints, Spec §SC-004, FR-010]
- [x] CHK022 Is the out-of-scope set (other ledger.py commands, ledger.py cutover) explicit? [Scope, Spec §Assumptions]
