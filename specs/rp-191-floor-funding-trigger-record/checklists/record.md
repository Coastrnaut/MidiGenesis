# Record checklist: RP-191

**Purpose**: Unit tests for the requirements of the floor and trigger record (completeness, clarity, consistency)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

## Completeness

- [x] CHK001 Is the source commit and section of the floor quote specified? [Completeness, FR-001]
- [x] CHK002 Is the set of literals to quote enumerated so a count can be checked (16 + 1 confirmation + 1 superseded)? [Completeness, SC-001]
- [x] CHK003 Are all six trigger files (rule, 001, 002, 003 draft, 003, 004) named? [Completeness, FR-004]
- [x] CHK004 Is the F0b-4 receipt search defined, including who repeats it and when? [Completeness, FR-007]
- [x] CHK005 Are open items (owner words or engineering output not yet present) required to be listed? [Completeness, FR-010]

## Clarity

- [x] CHK006 Is "decision 1" defined with its source? [Clarity, Assumptions]
- [x] CHK007 Is "blob hashes unchanged" defined as a concrete comparison? [Clarity, Assumptions]
- [x] CHK008 Is the single disposition of amendment 003 and its source stated without hedging? [Clarity, FR-005]
- [x] CHK009 Is research's reading of the rule set vs decision 1 labelled as research's, not an owner literal? [Clarity, FR-006]

## Consistency

- [x] CHK010 Do FR-005 and the Clarifications give the same disposition? [Consistency]
- [x] CHK011 Are the two floor arithmetic statements (steer vs b136) both kept with their conditions and not merged? [Consistency, Edge Cases]
- [x] CHK012 Is the stale 12-09 audit row handled without editing the audit? [Consistency, Edge Cases]

## Scope and safety

- [x] CHK013 Are outcome-blind and holdout-prune rules stated? [Coverage, FR-009]
- [x] CHK014 Is editing any sealed, frozen or registered file excluded? [Coverage, FR-008]
- [x] CHK015 Is the evidence log for checks named (status.md)? [Traceability]
- [x] CHK016 Is the no-back-dating rule for a late receipt stated? [Edge Cases, SC-004]
