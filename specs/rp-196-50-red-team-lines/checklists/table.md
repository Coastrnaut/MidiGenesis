# Table checklist: RP-196

**Purpose**: Unit tests for the requirements of the 50-line closure table
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

## Completeness

- [x] CHK001 Is the exact list of 50 ids given with its source? [Completeness, FR-001]
- [x] CHK002 Are all per-line fields named (source, severity, disposition, sections, change, group, evidence, state, PASS)? [Completeness, FR-002, FR-003]
- [x] CHK003 Is the b140 annex scope (F1-F13 only) defined? [Completeness, FR-005]
- [x] CHK004 Are the counts to report enumerated? [Completeness, FR-006]

## Clarity

- [x] CHK005 Is "non-writer" defined (wrote none of v6-v6.6) and who may fill PASS stated? [Clarity, FR-004]
- [x] CHK006 Is the cited design commit fixed and the re-check trigger stated? [Clarity, FR-007]
- [x] CHK007 Is the "text check" column distinguished from a PASS? [Clarity, Clarifications]
- [x] CHK008 Is the severity source for each review family stated (b101, b82, b89)? [Clarity, Assumptions]

## Consistency

- [x] CHK009 Do the disposition counts in the spec match b103 §3.1 (43/3/2 + 2)? [Consistency, SC-002]
- [x] CHK010 Is the open blocker/major figure in the user story consistent with the severity assumptions (3 + 17 + 13 = 33)? [Consistency, US3]
- [x] CHK011 Is the b110/b114 exclusion consistent across spec and plan? [Consistency]

## Coverage and safety

- [x] CHK012 Are rows whose fix lies outside the design (n1, n2) covered? [Coverage, Edge Cases]
- [x] CHK013 Is the handling of a needed design change (handoff to RP-190, no edit) stated? [Coverage, FR-008]
- [x] CHK014 Are outcome-blind and holdout rules stated? [Coverage, FR-009]
- [x] CHK015 Is the ledger acceptance (SC-006) separated from what this feature can reach now? [Measurability]
- [x] CHK016 Is an evidence log (status.md) named for the recounts? [Traceability, Gap]
