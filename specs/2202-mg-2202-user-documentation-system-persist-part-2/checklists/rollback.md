# Rollback Checklist: A patch that fails leaves the song unchanged

**Purpose**: quality of the requirements for a refused patch
**Created**: 2027-01-01
**Feature**: [spec.md](../spec.md)

**Note**: an independent reader ticks these boxes; `[x]` means that the requirement is well written, not that code is done.

## Completeness and clarity

- [ ] CHK001 Is it defined which kinds of patch are covered? [Clarity, Spec §Clarifications]
- [ ] CHK002 Is "byte-identical" defined by what is compared? [Clarity, Spec §Clarifications, FR-001]
- [ ] CHK003 Are failures at the first, a middle and the last place all covered? [Coverage, Spec §FR-001, SC-001]
- [ ] CHK004 Is it specified what the person is told about the failing step? [Completeness, Spec §FR-002]

## Measurability and scope

- [ ] CHK005 Is it stated which places are checked one by one and which only by random patches? [Measurability, Spec §Assumptions]
- [ ] CHK006 Does the spec say openly under which ids the work was done and that the ledger name is wrong? [Assumption, Spec §Background]
