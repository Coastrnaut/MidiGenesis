# Build Requirements Quality Checklist: mg_ledger library, validate and the differential harness

**Purpose**: Unit tests for the requirements of MG-837 (R6-261) at merge-gate depth (domain set: build)
**Created**: 2026-12-04
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)
**Audience**: autonomous feature agent and the lead at merge; scope: this feature (out of scope per preamble P2)

`[x]` means the reviewer judged the requirements-quality criterion met, not that implementation is done.

## Requirement Completeness

- [ ] CHK001 Does every user story have Given/When/Then acceptance scenarios, including negative cases? [Completeness, Spec §User Stories 1-3]
- [ ] CHK002 Are the three historical ledger fixtures identified unambiguously (which revisions, where they come from)? [Completeness, Spec §US1 AS2, Plan §A2]
- [ ] CHK003 Is the list of planted invalid cases complete with respect to the existing ledger tests named in the spec? [Completeness, Spec §US2 AS2, Data model]
- [ ] CHK004 Are the commands and options of `mg_ledger` in this feature's scope fully listed? [Completeness, Spec §FR-001, Contract]
- [ ] CHK005 Is the behaviour when `ledger.py validate` stops with an internal error specified for `mg_ledger`? [Completeness, Spec §FR-006, US2 AS3]
- [ ] CHK006 Are the environment overrides `mg_ledger` must honour listed? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK007 Is "byte-identical" defined precisely (indentation, separators, escaping, number spelling, line endings, trailing newline)? [Clarity, Spec §FR-002, FR-003]
- [ ] CHK008 Is "same messages" defined as same lines, same order and same summary line? [Clarity, Spec §FR-004]
- [ ] CHK009 Is "line for line" stdout comparison defined with respect to line-ending differences? [Clarity, Plan §Differential harness]
- [ ] CHK010 Are success criteria measurable (counts, percentages, time limit)? [Measurability, Spec §SC-001..SC-005]
- [ ] CHK011 Is "planted case" defined, including what it may create and how its expected message is stated? [Clarity, Spec §Key Entities, Data model]

## Requirement Consistency

- [ ] CHK012 Do the Clarifications (byte identity, offline, line endings) agree with FR-002, FR-003 and FR-011 and with plan Assumptions A1? [Consistency]
- [ ] CHK013 Do the test names in the spec, the plan and the prompt agree exactly? [Consistency, Spec §FR-012, Plan §Tests]
- [ ] CHK014 Is the statement that ledger.py and CLAUDE.md stay unchanged consistent across spec and plan? [Consistency, Spec §FR-011, Plan §Summary]

## Error and Exit-Code Semantics

- [ ] CHK015 Are exit codes defined for valid, invalid, internal error, unreadable ledger and usage errors, with no new code beyond 0/1/2? [Coverage, Spec §US3 AS3, Contract]
- [ ] CHK016 Is it specified that `validate` never writes the ledger and that the harness checks it? [Coverage, Spec §FR-007, US2 AS1-2]

## Traceability

- [ ] CHK017 Does every acceptance scenario map to one of the three named tests and to the evidence file? [Traceability, Spec §FR-012]
- [ ] CHK018 Is the evidence path and content named? [Traceability, Plan §Evidence]

## Constraints

- [ ] CHK019 Is the portability rule (standard C++20, CMake/CTest, no Windows-only headers or calls, no cmd/powershell) stated as a requirement and made checkable? [Constraint, Spec §FR-010, SC-005]
- [ ] CHK020 Are Qt-free core, offline default (zero outbound connections, no download, 0 USD) and no product source change stated? [Constraint, Spec §FR-011]
- [ ] CHK021 Is it stated that no credentials or private data enter the evidence (the report holds only case names, exit codes, line counts and hashes)? [Constraint, Gap]
- [ ] CHK022 Are the known deviations from Python's behaviour documented with their scope? [Assumption, Plan §Known issues]

## Dependencies and Assumptions

- [ ] CHK023 Are dependencies on Python 3 and on full git history stated, with the behaviour when they are missing? [Dependency, Spec §Assumptions, Plan §Tests]
- [ ] CHK024 Is the coordination with MG-836 (shared tools folder, helpers) documented? [Dependency, Spec §Assumptions, Plan §Design]
