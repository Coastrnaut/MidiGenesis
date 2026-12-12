# CLI Selector Requirements Checklist: studio auto log addresses an album run

**Purpose**: Unit tests for the requirements of MG-1137 (selector, refusals, result members, schemas, tests)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Is the album selector's input (flag, value range) and the branch it resolves specified? [Completeness, Spec §FR-001]
- [ ] CHK002 Are the result members for album runs (run, album_run, records, chain) specified? [Completeness, Spec §FR-001, data-model.md]
- [ ] CHK003 Is every refusal given an exit code and a diagnostic code? [Completeness, Spec §FR-002..FR-004, contract]
- [ ] CHK004 Is the `run` member of the album result and the `log_run` description specified? [Completeness, Spec §FR-006]
- [ ] CHK005 Are the catalog schema changes (parameters, required list, output, examples) specified? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK006 Is "behaves exactly as today" for `--run` made measurable (same members and bytes, same exits, named tests)? [Clarity, Spec §FR-005, SC-002]
- [ ] CHK007 Is the difference between an album run number and a decision-log index defined? [Clarity, Spec §Key Entities]

## Requirement Consistency

- [ ] CHK008 Do the ledger note (auto status too) and the spec scope (auto log only) agree, with the reason recorded? [Consistency, Spec §Clarifications]
- [ ] CHK009 Is the missing-selector refusal consistent with the parameter schema no longer requiring `run`? [Consistency, Spec §Clarifications, research R3]
- [ ] CHK010 Are the existing test names cited in the spec the registered names? [Consistency, Spec §SC-002, US2 scenario 4]

## Scenario and Edge Case Coverage

- [ ] CHK011 Are both-numbered-1 song and album runs covered (A6)? [Coverage, Spec §US1 scenario 4]
- [ ] CHK012 Are invalid values, a branch without a session, no_tracks runs and track-loop sessions covered? [Edge Case, Spec §Edge Cases]

## Non-Functional

- [ ] CHK013 Are read-only, offline and Qt-free core stated? [Non-Functional, Spec §FR-008]

## Dependencies and Assumptions

- [ ] CHK014 Is the source of the change (research b63 P1, rulings 46/49) and the later E31 entry change named? [Dependency, Spec §Input, Assumptions]
- [ ] CHK015 Is the interaction with MG-1111 (same files, same result schema) recorded? [Dependency, plan Structure Decision]
