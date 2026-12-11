# Retirement Requirements Quality Checklist: Entry retirements, kit-operation migration and recovery

**Purpose**: Test the written requirements for retirement safety, history proof, kit parity and the recovery invariant before tasks and implement.
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means a reviewer judged the requirement text meets the item; it does not mean the work is done. `/speckit-implement` reads these marks and does not change them.

## Retirement safety

- [ ] CHK001 Is the condition under which an id may retire stated exactly, tied to MG-1015's query? [Clarity, Spec §FR-001]
- [ ] CHK002 Is the set of files removed per retired id listed, with the rule for shared files? [Completeness, Spec §FR-002, Edge Cases]
- [ ] CHK003 Is the handling of registration paths stated, with the check that proves the registration list is unchanged? [Completeness, Spec §FR-002, Clarifications]
- [ ] CHK004 Are frozen records, out-repo manifests, recorded evidence, gated specs, `.autonomy/`, repath.cpp and holdout paths named as untouched? [Safety, Spec §FR-008]
- [ ] CHK005 Are `research-decides` and `invariant-tests` rows explicitly left unchanged? [Coverage, Edge Cases]

## History proof

- [ ] CHK006 Are the fields of the retirement record and the rule linking each to the historical commit defined? [Completeness, Spec §FR-003, data-model]
- [ ] CHK007 Is the behaviour without Git history (no Git, not a work tree, shallow) stated so it is never a silent pass? [Clarity, Clarifications]
- [ ] CHK008 Is the outcome for a retired id in the registry readers defined (retired, not missing)? [Clarity, Spec §FR-004]

## Kit parity

- [ ] CHK009 Are the six operations named with versions and source entries? [Completeness, Spec §FR-005, research R3]
- [ ] CHK010 Is the parity reference defined, including that expected values are hand-copied with source and commit? [Clarity, Spec §FR-006, Clarifications]
- [ ] CHK011 Is the redesign path (when parity cannot hold) defined with research approval? [Coverage, Spec §FR-006]
- [ ] CHK012 Is a planted negative required for every operation? [Coverage, Spec §FR-006]
- [ ] CHK013 Is the order "operation passes before its entry form retires" stated? [Dependency, Spec §FR-005]

## Recovery

- [ ] CHK014 Are the kill points, the stand-in and the exactly-once rule defined? [Clarity, Spec §FR-007, Clarifications]
- [ ] CHK015 Is the resend mutation required and its handling (run once, not committed) stated? [Completeness, Spec §FR-007]
- [ ] CHK016 Is the no-automatic-resend of an uncertain request stated consistently with CLAUDE.md? [Consistency, Clarifications]

## Measurability and dependencies

- [ ] CHK017 Can SC-001 to SC-005 be measured from the record, the test results and a diff? [Measurability, Spec §SC-001..SC-005]
- [ ] CHK018 Are predecessors (MG-1015, MG-1016, MG-1043, MG-1044, MG-1046, MG-1082) and S8 order named? [Dependency, Input, plan]
