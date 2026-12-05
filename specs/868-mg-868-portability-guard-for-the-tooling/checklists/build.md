# Build Requirements Quality Checklist: Portability guard for the tooling

**Purpose**: Unit tests for the requirements of MG-868 (R6-292) at the merge gate (domain set: build)
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)
**Audience**: autonomous feature agent and the lead at merge; scope this feature, out of scope per P2

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the
implementation is complete.

## Requirement Completeness

- [ ] CHK001 Does every user story carry Given/When/Then acceptance scenarios, including negative (hit) and positive (non-hit) cases? [Completeness, Spec §User Stories 1-3]
- [ ] CHK002 Is the guarded area (which folders and file types) defined exhaustively, including what "the CTest drivers" means? [Completeness, Spec §Context]
- [ ] CHK003 Is every hit rule named in FR-002 defined with the constructs it matches? [Completeness, Spec §FR-002, Plan §Rules]
- [ ] CHK004 Are the planted cases required to cover each rule, including the windows.h include in tools/ and the powershell call in a CTest driver? [Completeness, Spec §FR-005]
- [ ] CHK005 Is the allowlist content (files, allowed rules, kind, reason) specified rather than left to implementation? [Completeness, Spec §FR-004, Plan §Allowlist]
- [ ] CHK006 Is the disposition of every hit in the current tree documented (allowlisted, made portable or follow-up)? [Completeness, Spec §FR-007, Research §R3]

## Requirement Clarity

- [ ] CHK007 Are "hit", "rule statement" and "allowlisted hit" defined so a reviewer can decide each case? [Clarity, Spec §Context]
- [ ] CHK008 Is the treatment of C++ string literals and `_WIN32` conditionals stated explicitly with its rationale? [Clarity, Spec §Context, §FR-003]
- [ ] CHK009 Are the success criteria measurable (case counts, allowlist size bound, runtime bound)? [Measurability, Spec §SC-001..004]
- [ ] CHK010 Is "stale allowlist entry" defined, and is the difference between permanent, temporary and exclusion entries clear? [Clarity, Spec §FR-004, §US3-5]

## Requirement Consistency

- [ ] CHK011 Do the spec requirements agree with the Clarifications (offline, 0 USD) and the plan Assumptions (lead decisions)? [Consistency, Spec §Clarifications, Plan §Assumptions]
- [ ] CHK012 Is the scope "cmake/*.cmake except cmake/owner/" consistent between spec Context, Edge Cases and the plan's allowlist exclusions? [Consistency]
- [ ] CHK013 Do the output lines and exit codes agree between FR-001 and the contract? [Consistency, Spec §FR-001, Contract]

## Error and Exit-code Semantics

- [ ] CHK014 Are exit codes 0/1/2 defined using the existing mg_repo_check codes, with no new codes? [Clarity, Spec §FR-001]
- [ ] CHK015 Is the behaviour for an unreadable guarded file specified (input error, never skipped silently)? [Edge Case, Spec §Edge Cases]

## Traceability

- [ ] CHK016 Does each acceptance scenario map to a named test (governance.r6_tooling_portable or its self-test) and to the evidence file? [Traceability, Spec §FR-005, §FR-007, Plan §Files]
- [ ] CHK017 Are the CTest names, the subcommand name and the evidence path given exactly? [Traceability, Contract, Spec §FR-007]

## Constraints

- [ ] CHK018 Are the Qt-free, offline, no-process-start and no-repository-write constraints stated for the check itself? [Constraints, Spec §FR-006]
- [ ] CHK019 Is it required that evidence carries no credentials or user home paths? [Constraints, Gap]
- [ ] CHK020 Is the boundary "no src/ change, no ledger write" stated? [Constraints, Spec §Assumptions]

## Edge Cases and Dependencies

- [ ] CHK021 Are line-numbering edge cases (continued directives, multi-line raw strings, bracket comments) addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK022 Is the dependency on concurrently merging features (MG-860 and others adding tooling) and the re-run after merging main addressed? [Dependency, Spec §Assumptions]
- [ ] CHK023 Is the known detection limit (obfuscated concatenation) documented as a known issue? [Assumption, Plan §Known issues]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
