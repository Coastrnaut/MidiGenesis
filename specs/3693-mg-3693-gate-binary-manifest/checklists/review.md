# Requirements Review Checklist: Gate manifest binds compiler version and binary hashes

**Purpose**: Requirements quality of the build block and the drop-match command
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer (here the lead-agent under the autonomous rule, CLAUDE.md "Review checklists before
implement") judged the requirement-writing criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Are all fields of the build block named, with types, in one place? [Completeness, Spec §FR-002, data-model.md]
- [x] CHK002 Is the source of the compiler path and of the Qt version stated, including the bare-name cache case? [Completeness, Spec §Assumptions, research R1/R3]
- [x] CHK003 Is "every built executable and DLL" bounded (which folder, recursion, extensions)? [Completeness, Spec §FR-005, Clarifications]
- [x] CHK004 Are all four outcomes of the drop match defined with exit codes and printed lines? [Completeness, Spec §FR-007/FR-008, contracts/drop-match.md]
- [x] CHK005 Is "passed gate manifest" defined? [Completeness, research R5, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK006 Is "full compiler version" defined for cl and for other compilers? [Clarity, Spec §FR-003, research R2]
- [x] CHK007 Is "unknown, never blank" stated for every unreadable source (no cache, missing compiler, no line)? [Clarity, Spec §FR-003, US2]
- [x] CHK008 Is the accepted SHA256SUMS line syntax exact? [Clarity, Spec §FR-008, Clarifications]
- [x] CHK009 Is the minimum commit prefix quantified? [Clarity, Spec §Clarifications, Edge Cases]

## Requirement Consistency

- [x] CHK010 Do spec, data model and contract agree on the block's fields (compiler_path included)? [Consistency, Spec §FR-002]
- [x] CHK011 Is the key position (after `steps`, before `gate_worktree`) the same in spec, contract and plan? [Consistency, Spec §FR-001]
- [x] CHK012 Do the exit codes agree between spec, data model and contract? [Consistency]
- [x] CHK013 Is `clean_tree` defined consistently with the existing `worktree_dirty`? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [x] CHK014 Can each success criterion be checked on planted inputs alone? [Measurability, Spec §SC-001..004, FR-010]
- [x] CHK015 Is the allowed change to existing manifest tests bounded ("only the added key")? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK016 Are multiple passed gates of one commit covered, with the tie-break? [Coverage, Spec §Edge Cases, Clarifications]
- [x] CHK017 Are subset drops and extra gate binaries covered? [Coverage, Spec §Edge Cases]
- [x] CHK018 Are failed or incomplete gate runs excluded explicitly? [Coverage, Spec §Edge Cases]
- [x] CHK019 Is a drop with no binaries, and a missing evidence folder, covered? [Edge Case, Spec §Edge Cases, FR-008]
- [x] CHK020 Is a resumed gate's block behaviour stated? [Edge Case, Spec §Edge Cases, FR-011]

## Non-Functional, Dependencies and Constraints

- [x] CHK021 Is the time cost of hashing at each write stated and bounded? [Non-Functional, plan Technical Context]
- [x] CHK022 Are offline, no-write and no-Python constraints stated for both parts? [Constraint, Spec §FR-009]
- [x] CHK023 Is the no-push-before-09:30 constraint recorded? [Constraint, Spec §Assumptions, plan]
- [x] CHK024 Is the compatibility of existing manifest readers (mg_ledger record, repo_check) addressed? [Dependency, contracts/build-block.md]
- [x] CHK025 Is the reason the writer stays in gate.cmake (planted test copies) recorded? [Assumption, plan Structure Decision]

## Notes

- Review fixes applied before ticking: FR-002 gained `compiler_path` (CHK010); Assumptions now name the generated
  compiler record, since the preset cache holds the bare name `cl` (CHK002); a drop with no binaries and a missing
  evidence folder were added (CHK019).
