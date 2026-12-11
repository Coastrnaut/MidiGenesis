# Security Requirements Checklist: Repo check for CLI auth (MG-1223)

**Purpose**: Unit tests for the requirements of the CLI auth repository check
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are all three forbidden behaviours (passing `--bare`, reading or copying an API-key variable, opening the credential file) each given a rule? [Completeness, Spec §FR-002..FR-004]
- [x] CHK002 - Is the list of API-key variable names fixed and complete enough to cover the CLAUDE.md amendment's "any API-key variable"? [Completeness, Spec §FR-003]
- [x] CHK003 - Is the scope defined by exact path rules, with exclusions? [Completeness, Spec §FR-001]

## Requirement Clarity

- [x] CHK004 - Is "passing `--bare`" defined by exact tokens rather than intent? [Clarity, Spec §FR-002, Clarifications]
- [x] CHK005 - Is "read or copy" defined by a fixed list of calls and shapes? [Clarity, Spec §FR-003]
- [x] CHK006 - Is the exception marker's form and its reason requirement stated? [Clarity, Spec §FR-005]

## Consistency

- [x] CHK007 - Do the contract table and FR-002/FR-003 list the same tokens for C++ and shell? [Consistency, contracts/cli-auth.md]
- [x] CHK008 - Are the legitimate safety shapes of User Story 2 consistent with the rules (none of them pairs a flag or name with a build or read call)? [Consistency, Spec US2, research.md]

## Scenario and Edge Coverage

- [x] CHK009 - Are comments, error messages, longer words (`--bare-metal`) and an empty scope covered? [Edge Case, Spec Edge Cases]
- [x] CHK010 - Is the exclusion of the API key ring and real_validation.cpp stated with its reason? [Coverage, Spec Edge Cases, Clarifications]

## Non-Functional

- [x] CHK011 - Is it stated that the check itself never opens a credential file, reads env or starts a program (Q6)? [Security, Spec §FR-008]
- [x] CHK012 - Are the output format and exit codes stated so CTest can assert them? [Measurability, Spec §FR-006, FR-007]
- [x] CHK013 - Is the limit of a text check (no semantic proof) stated, with group A's tests named as the behavioural proof? [Assumption, Spec Assumptions]

## Notes

- `/speckit-implement` reads these markers; it does not change them.
