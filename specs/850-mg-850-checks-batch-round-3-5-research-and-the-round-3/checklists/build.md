# Build Requirements Quality Checklist: Checks batch: round 3-5 research and the round 3 guides

**Purpose**: Unit tests for the requirements of MG-850 (R6-274), domain set "build" (preamble S4)
**Created**: 2026-12-04
**Audience**: autonomous feature agent and the lead at merge; depth = merge gate; scope = this feature (P2 out of scope)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Completeness

- [x] CHK001 Does every behaviour of the batch (four checks, the reader, the guide driver, the self-tests) have at least one Given/When/Then scenario? [Completeness, Spec §User Scenarios]
- [x] CHK002 Are negative cases written as scenarios for each of the four checks, with the number of planted defects stated? [Completeness, Spec §US2]
- [x] CHK003 Are all 15 preserved CTest names listed explicitly, including the foreach-generated ones? [Completeness, Spec §FR-005]
- [x] CHK004 Are the files to delete (four scripts, three harnesses) and the file kept (the reader) named with the reason? [Completeness, Spec §FR-008, §Assumptions]
- [x] CHK005 Is the unreadable-input path (missing note, unreadable register, unknown feature) specified with its exit code? [Completeness, Spec §Edge Cases]

## Clarity

- [x] CHK006 Is "identical verdict" defined measurably (exit code, defect lines, digest)? [Clarity, Spec §Key Entities, §SC-002]
- [x] CHK007 Are the summary and self-test pass lines quoted exactly as the tests match them? [Clarity, Spec §US1, §US2]
- [x] CHK008 Is "planted case" defined, and is it clear which harness each set of cases comes from? [Clarity, Spec §Key Entities]
- [x] CHK009 Are success criteria numeric (6 of 6 named tests, 100% of parity cases, 0 name differences, 0 remaining files)? [Measurability, Spec §SC-001..SC-004]

## Consistency

- [x] CHK010 Do the requirements agree with the Clarifications (all names kept; offline, 0 USD)? [Consistency, Spec §Clarifications, §FR-005, §FR-009]
- [x] CHK011 Does the spec's statement on the source register reader agree with the plan's Assumption A1 and the acceptance wording "all 5 ported scripts"? [Consistency, Spec §US3-4, Plan §Assumptions]
- [x] CHK012 Is the replacement of the guide check's ctest options by a driver consistent between spec FR-004 and plan A2? [Consistency]

## Error and exit-code semantics

- [x] CHK013 Are the exit codes 0/1/2 stated for every subcommand and unchanged from the scripts, with no new codes introduced? [Clarity, Spec §FR-002, contracts/cli.md]
- [x] CHK014 Is the behaviour defined when the CTest listing in the driver fails? [Edge Case, Spec §Edge Cases]

## Traceability

- [x] CHK015 Does every acceptance scenario map to a named CTest and an evidence file? [Traceability, Spec §Traceability]
- [x] CHK016 Are the evidence files and their required fields (command, exit code, log sha256, revision) named? [Traceability, Spec §Traceability]

## Constraints

- [x] CHK017 Is the portable rule (standard C++20, CMake/CTest, no Win32/cmd/powershell, no process start in the program) stated as a requirement? [Constraint, Spec §FR-004, §FR-009]
- [x] CHK018 Are Qt-free, offline default, privacy (no home path, no credential in evidence) stated? [Constraint, Spec §FR-009, §FR-010]
- [x] CHK019 Is it stated that no src/ (mg_core) code changes? [Constraint, Plan §Summary, P2]

## Notes

- `/speckit-implement` reads the checkbox state; it does not modify markers.
