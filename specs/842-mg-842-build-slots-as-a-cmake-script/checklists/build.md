# Build Requirements Quality Checklist: Build slots as a CMake script

**Purpose**: Merge-gate review of how the MG-842 requirements are written (build domain set)
**Created**: 2026-12-04
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the
implementation is done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 - Does every action (prepare, release, check, list) have at least one Given/When/Then scenario? [Completeness, Spec §US1]
- [x] CHK002 - Are negative scenarios specified for each refusal named in the failure line (dirty slot, failed pre-merge)? [Completeness, Spec §US2]
- [x] CHK003 - Are the remaining refusals (unknown action, slot outside 1..8, prepare without branch, check on a missing slot) specified? [Completeness, Spec §US2-4]
- [x] CHK004 - Is the behaviour of release on a non-existent slot specified, including its exit code? [Completeness, Spec §US1-6]
- [x] CHK005 - Is the configure step specified, including the preset used and the NO_CONFIGURE case? [Completeness, Spec §US1-3, FR-002]
- [x] CHK006 - Is the parity comparison specified with its scenario list and the compared fields? [Completeness, Spec §US3-1]
- [x] CHK007 - Are the contents of the switch-over document specified? [Completeness, Spec §US3-2, Plan §switch.md]

## Requirement Clarity

- [x] CHK008 - Is "dirty slot" defined in a measurable way (which changes count, including untracked files and a mid-merge slot)? [Clarity, Spec §US2-1, US2-5, Data model]
- [x] CHK009 - Is "same git state" defined by named fields (branch, commit, clean/dirty, worktree list)? [Clarity, Spec §US3-1]
- [x] CHK010 - Is the default pre-merge command and its appended arguments stated exactly, including when `--feature` is passed? [Clarity, Spec §FR-005, Edge Cases]
- [x] CHK011 - Is the list output format specified exactly (fields, order, separators, output stream)? [Clarity, Spec §FR-006]
- [x] CHK012 - Are the success criteria countable (0 dirty releases, 0 differences, 2 named tests)? [Measurability, Spec §SC-001..SC-004]

## Requirement Consistency

- [x] CHK013 - Do the requirements agree with the Clarifications (scratch repositories only, offline, ps1 unchanged)? [Consistency, Spec §Clarifications, FR-009, FR-010]
- [x] CHK014 - Is the single intended difference to the ps1 (CORE) stated identically in spec, plan and contract? [Consistency, Spec §Edge Cases, Plan §A5, Contract]
- [x] CHK015 - Do plan Assumptions agree with the spec (slot root, PREMERGE_COMMAND shape, CONFIGURE_PRESET test-only)? [Consistency, Plan §Assumptions]
- [x] CHK016 - Is the evidence file naming consistent between the lead brief (parity.md) and the R6-266 prompt (slot-parity)? [Consistency, Plan §Summary]

## Error and Exit-Code Semantics

- [x] CHK017 - Are exit codes specified for success, every refusal and the check action? [Completeness, Spec §FR-007, Contract]
- [x] CHK018 - Is it stated that no studio CLI exit code or diagnostic code is added? [Consistency, Spec §FR-008]
- [x] CHK019 - Are refusal messages specified with text that names the slot and the reason? [Clarity, Contract §Refusal texts]
- [x] CHK020 - Is the state after each refusal specified (slot unchanged, stays on its branch)? [Completeness, Spec §US2-1..US2-3]

## Traceability

- [x] CHK021 - Does every acceptance scenario map to a named test or to the parity evidence? [Traceability, Spec §SC-001..SC-003, Plan §Tests]
- [x] CHK022 - Are the evidence files named (parity.md, switch.md, logs with sha256) for each acceptance item? [Traceability, Spec §SC-003, SC-005, Plan §Source Code]
- [x] CHK023 - Is the `ctest -N` test-name diff requirement stated with where it is recorded? [Traceability, Spec §FR-010, SC-004]

## Constraints

- [x] CHK024 - Is the portable rule stated (no PowerShell, cmd, Win32, COM, .NET; no below-normal priority; no download, no network)? [Constraint, Spec §FR-008]
- [x] CHK025 - Is the Qt-free core and no-product-source-change boundary stated? [Constraint, Spec §FR-008]
- [x] CHK026 - Is it stated that tests never touch the real slots and that no credentials or private paths appear in evidence? [Constraint, Spec §FR-010, Gap]
- [x] CHK027 - Is B6 (no core preset configured by the slot script) stated? [Constraint, Spec §Edge Cases]
- [x] CHK028 - Is the reason the parity harness may use PowerShell (outside new code and CTest) documented? [Constraint, Plan §A6]

## Notes

- Domain set: build (preamble S4). Scope: this feature; out of scope per preamble P2.
