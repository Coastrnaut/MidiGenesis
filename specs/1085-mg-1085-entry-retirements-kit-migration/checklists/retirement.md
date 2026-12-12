# Retirement Requirements Quality Checklist: Entry retirements, kit-operation migration and recovery

**Purpose**: Test the written requirements for retirement safety, history proof, kit parity and the recovery invariant before tasks and implement.
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means a reviewer judged the requirement text meets the item; it does not mean the work is done. `/speckit-implement` reads these marks and does not change them.

## Retirement safety

- [x] CHK001 Is the condition under which an id may retire stated exactly, tied to MG-1015's query? [Clarity, Spec §FR-001]
- [x] CHK002 Is the set of files removed per retired id listed, with the rule for shared files? [Completeness, Spec §FR-002, Edge Cases]
- [x] CHK003 Is the handling of registration paths stated, with the check that proves the registration list is unchanged? [Completeness, Spec §FR-002, Clarifications]
- [x] CHK004 Are frozen records, out-repo manifests, recorded evidence, gated specs, `.autonomy/`, repath.cpp and holdout paths named as untouched? [Safety, Spec §FR-008]
- [x] CHK005 Are `research-decides` and `invariant-tests` rows explicitly left unchanged? [Coverage, Edge Cases]

## History proof

- [x] CHK006 Are the fields of the retirement record and the rule linking each to the historical commit defined? [Completeness, Spec §FR-003, data-model]
- [x] CHK007 Is the behaviour without Git history (no Git, not a work tree, shallow) stated so it is never a silent pass? [Clarity, Clarifications]
- [x] CHK008 Is the outcome for a retired id in the registry readers defined (retired, not missing)? [Clarity, Spec §FR-004]

## Kit parity

- [x] CHK009 Are the six operations named with versions and source entries? [Completeness, Spec §FR-005, research R3]
- [x] CHK010 Is the parity reference defined, including that expected values are hand-copied with source and commit? [Clarity, Spec §FR-006, Clarifications]
- [x] CHK011 Is the redesign path (when parity cannot hold) defined with research approval? [Coverage, Spec §FR-006]
- [x] CHK012 Is a planted negative required for every operation? [Coverage, Spec §FR-006]
- [x] CHK013 Is the order "operation passes before its entry form retires" stated? [Dependency, Spec §FR-005]

## Recovery

- [x] CHK014 Are the kill points, the stand-in and the exactly-once rule defined? [Clarity, Spec §FR-007, Clarifications]
- [x] CHK015 Is the resend mutation required and its handling (run once, not committed) stated? [Completeness, Spec §FR-007]
- [x] CHK016 Is the no-automatic-resend of an uncertain request stated consistently with CLAUDE.md? [Consistency, Clarifications]

## Measurability and dependencies

- [x] CHK017 Can SC-001 to SC-005 be measured from the record, the test results and a diff? [Measurability, Spec §SC-001..SC-005]
- [x] CHK018 Are predecessors (MG-1015, MG-1016, MG-1043, MG-1044, MG-1046, MG-1082) and S8 order named? [Dependency, Input, plan]

## Review notes (2026-12-11)

All 18 met after one spec fix: CHK009 FR-005 now names the six operation ids with versions. The rest were met as
written (CHK003, CHK007, CHK010, CHK014 and CHK016 through the clarifications; CHK018 through the input, assumptions
and plan).
