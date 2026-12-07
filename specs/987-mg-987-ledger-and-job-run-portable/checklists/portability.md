# Portability and Unchanged-Output Requirements Checklist: MG-987

**Purpose**: Unit tests for the requirements of moving tools/ledger and tools/job_run onto the seam
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is every current `_WIN32` site of tools/ledger named with its purpose? [Completeness, Spec §US1]
- [x] CHK002 Is the treatment of the tooling-portable allowlist entry for the moved file specified? [Completeness, Spec §FR-003]
- [x] CHK003 Is the ordering dependency on chore C23 stated with both outcomes (landed / not landed)? [Completeness, Spec §US2, FR-004]
- [x] CHK004 Are the job_run behaviours that must stay unchanged enumerated? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK005 Is "output unchanged" defined by named evidence (case sets with no expected-file edits, old/new validate byte comparison)? [Clarity, Spec §FR-002, SC-002, SC-003]
- [x] CHK006 Are the scan patterns and scanned folders of ledger_cpp.r7_portable listed? [Clarity, Contract]
- [x] CHK007 Is the source of the "old" binary for the comparison stated? [Clarity, Clarifications, Quickstart]

## Requirement Consistency

- [x] CHK008 Is the git-start change (narrow to wide pipe) consistent between clarifications, research and edge cases? [Consistency]
- [x] CHK009 Does the SC-001 baseline count match the actual sites? [Consistency, Spec §SC-001]

## Acceptance Criteria and Coverage

- [x] CHK010 Does each success criterion have a pass/fail check? [Measurability]
- [x] CHK011 Are refusal cases for unquotable arguments (`"`, `%`) retained as a requirement? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Is the Linux build outcome worded so a missing toolchain is never a pass? [Measurability, Spec §FR-006]
- [x] CHK013 Is the self-test (planted defect) of the scan required? [Coverage, Spec §FR-005]

## Dependencies

- [x] CHK014 Is the dependency on MG-986's seam and on mg_ledger_lib not linking mg_core stated? [Dependency, Spec §FR-001]

## Job runner seam (added 2026-12-07 after the C23 merge)

- [ ] CHK015 Is the seam home of the job runner (one tree-owning entry point with a Windows and a POSIX implementation, mg_job_run only calling it) stated, and consistent between the clarifications, US2 and the plan? [Completeness, Clarifications, Spec §US2, Plan]
- [ ] CHK016 Does SC-005 name the CTests that prove unchanged job runner behaviour and the case count (12 job-run cases plus the build-token test)? [Measurability, Spec §SC-005]
- [ ] CHK017 Is the Windows command-line rule (the child receives the raw text after the runner's own name) kept as an explicit requirement after the move? [Clarity, Clarifications]
- [ ] CHK018 Are the usage and exec-failure outcomes (exit 2 without a command, POSIX exit 127 when the command cannot start) specified? [Edge Case, Spec §Edge Cases]
- [ ] CHK019 Is the C23 behaviour that must survive the move (console hosts spared, shared sccache server pre-started outside the job) part of FR-004, not only of the story text? [Consistency, Spec §FR-004, US2]
- [ ] CHK020 Does FR-005 put tools/job_run in the portability scan, consistent with the contract's folder list? [Consistency, Spec §FR-005, Contract]
- [ ] CHK021 Does FR-003 say when the tools/job_run allowlist entry is removed, so the allowlist stays exact? [Completeness, Spec §FR-003]
