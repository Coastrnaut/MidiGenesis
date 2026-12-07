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
