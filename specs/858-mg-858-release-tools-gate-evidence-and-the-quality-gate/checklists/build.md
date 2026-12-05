# Build Requirements Quality Checklist: Release tools: gate evidence and the quality gate

**Purpose**: Unit tests for the requirements of MG-858 (build domain set) before tasks and implementation
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

**Ownership**: reviewer-owned; `[x]` means the reviewer found the requirements-quality criterion met, not that work is done.
Audience: autonomous feature agent and the lead at merge; depth: merge gate; scope: this feature (P2 exclusions apply).

## Requirement Completeness

- [ ] CHK001 Does every user story have Given/When/Then acceptance scenarios, including negative ones? [Completeness, Spec §User Stories]
- [ ] CHK002 Are all four kept CTest names and the batch-parity test named as the feature's tests? [Completeness, Spec §FR-006, §SC-003]
- [ ] CHK003 Are every mode and option of both old tools accounted for (ported, moved to a driver, or explicitly dropped)? [Completeness, Spec §FR-001..FR-003]
- [ ] CHK004 Is the fate of the Python harness behind `governance.quality_gate_negative` specified case by case? [Completeness, Spec §US3]
- [ ] CHK005 Are all live callers of the deleted files identified (docs, register entries, the reconciliation script import)? [Completeness, Spec §FR-008]
- [ ] CHK006 Are the program-starting parts (git, gh, cmake, ctest, probe) assigned to drivers with defined inputs? [Completeness, Plan §Design 2, 5]

## Requirement Clarity

- [ ] CHK007 Is "unchanged verdict" defined measurably (exit code, defect count, digest of sorted defect lines)? [Clarity, Spec §FR-007, Plan §Design 8]
- [ ] CHK008 Are the exact pass lines and rejection texts that tests match quoted in the spec? [Clarity, Spec §US1-US3]
- [ ] CHK009 Is "current tree" for parity defined given the report-string rename (old before, new after)? [Clarity, Plan §Assumptions]
- [ ] CHK010 Is "live caller" distinguished from historical evidence and research-owned files? [Clarity, Spec §FR-008]
- [ ] CHK011 Are the three report strings that may change named, so no other content change is allowed? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK012 Do the FRs agree with the Clarifications answer (offline, 0 USD) and the opt-in CI query? [Consistency, Spec §Clarifications, §FR-010]
- [ ] CHK013 Do plan Assumptions (timeouts, PROCESSORS list, parity phases) agree with FR-006 and FR-007? [Consistency, Plan §Assumptions]
- [ ] CHK014 Is the planted-case count consistent between spec (26 plus clean/flaky/no-list) and the kept summary line (27)? [Consistency, Spec §US1]
- [ ] CHK015 Is the test list size (1330) consistent between SC-002 and the recorded before list? [Consistency, Spec §SC-002]

## Error and Exit-Code Semantics

- [ ] CHK016 Are exit codes 0/1/2 specified for both subcommands, including a missing known-commits input? [Coverage, Spec §FR-001, §FR-003, Contract]
- [ ] CHK017 Are unreadable inputs (ledger, manifest, report, JUnit) given defined outcomes? [Edge Case, Spec §US1-4, Contract]
- [ ] CHK018 Is it stated that no new exit code or verdict category is introduced? [Consistency, Spec §FR-001, §FR-003]

## Scenario and Edge Case Coverage

- [ ] CHK019 Are the retry (`--repeat until-pass:2`) flaky-pass and failed-twice cases specified? [Edge Case, Spec §Edge Cases]
- [ ] CHK020 Are scan skips (size, NUL, key file, credential names, fake markers, bare key headers) specified? [Edge Case, Spec §Edge Cases]
- [ ] CHK021 Is the non-git scan root behaviour (pruned walk) specified? [Edge Case, Spec §Edge Cases]
- [ ] CHK022 Is the check without a build tree (stale check skipped) specified? [Edge Case, Spec §Edge Cases]

## Traceability

- [ ] CHK023 Does every acceptance scenario map to a named CTest and an evidence file (parity.md, ctest name lists)? [Traceability, Spec §US1-4, Plan §Design 8]
- [ ] CHK024 Is the parity record path and its format named? [Traceability, Spec §FR-007, Data model]

## Constraints

- [ ] CHK025 Is the Qt-free, no-process-start, no `cmd`/`powershell`/Windows API rule stated for code and CMake? [Constraint, Spec §FR-009]
- [ ] CHK026 Is the offline default (zero outbound connections in every test) stated? [Constraint, Spec §FR-010]
- [ ] CHK027 Are privacy rules stated (never print a term or key, key file never opened, no home paths or credentials in evidence)? [Constraint, Spec §FR-005, Plan §Constitution]
- [ ] CHK028 Is the no-src/ boundary (tooling, tests and docs only) stated? [Constraint, Plan §Summary, Spec §FR-009]

## Notes

- `/speckit-implement` reads checklist state but never changes markers.
