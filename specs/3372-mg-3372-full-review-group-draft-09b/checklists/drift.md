# Drift Requirements Checklist: MG-3372

**Purpose**: Review the requirements for re-render drift before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/drift.md)

`[x]` means a reviewer judged the requirement text sound; it says nothing about the implementation.

## Comparison

- [ ] CHK001 Is it stated that the comparison happens before anything is saved, with the reason a later check would not do? [Completeness, Spec §FR-001, research R1]
- [ ] CHK002 Is the compared take defined (same plan hash and seed, newest of several)? [Clarity, Spec §FR-001, Edge Cases]
- [ ] CHK003 Is the comparison source defined, including a missing or unreadable saved revision? [Edge Case, Clarifications Q2]
- [ ] CHK004 Is it stated whether a same-build difference counts as drift? [Clarity, Clarifications Q1]

## Drift record and refusal

- [ ] CHK005 Are all drift record fields named, with when each is present? [Completeness, Spec §FR-002, data-model]
- [ ] CHK006 Are the refusal code, exit code, text message and "nothing written" stated without conflict across spec, plan and contract? [Consistency, Spec §FR-003, contract]
- [ ] CHK007 Is the JSON and MCP form of the refusal defined? [Completeness, Clarifications Q4, contract]
- [ ] CHK008 Is the first difference tied to the existing replay answer so the two cannot disagree? [Consistency, Spec §FR-006]

## Accept path

- [ ] CHK009 Is the accepted take's lineage, marker and record stated, and what happens to an approval? [Completeness, Spec §FR-004, Clarifications Q5]
- [ ] CHK010 Are `--accept-drift` with no drift and without `--regenerate` defined? [Edge Case, Spec Edge Cases]

## No-drift cases

- [ ] CHK011 Are the identical re-render and the other-seed re-render defined as no drift? [Coverage, Spec §FR-005, US2]
- [ ] CHK012 Is a hand-edited saved take excluded from the comparison, with its outcome? [Edge Case, Spec Edge Cases]

## Outputs, fixtures and scope

- [ ] CHK013 Are the changed schemas, the error-code table and the golden named, and MIDI identity for non-drifting flows stated? [Completeness, Spec §FR-007, plan Design]
- [ ] CHK014 Is the engine-change stand-in described precisely enough to reproduce, and kept out of product hosts? [Measurability, Assumptions, plan Tests]
- [ ] CHK015 Are the three planted faults named with the observable that catches each? [Measurability, plan Tests]
- [ ] CHK016 Is the dependency on MG-3361 stated, and is each ledger AC traced? [Dependency, Traceability, Assumptions, AC table]

## Notes

- Boxes stay open for an independent reader; the author's review notes follow the review commit.

## Author review (2026-12-22, boxes left open for the reader)

- CHK001: FR-001, research R1. CHK002: FR-001 and Edge Cases (newest). CHK003: Clarifications Q2, Edge Cases.
- CHK004: Clarifications Q1. CHK005: FR-002, data-model. CHK006: exit 7 in US1, FR-003, contract (fixed at plan).
- CHK007: Q4, contract. CHK008: FR-006, research R2. CHK009: FR-004, Q5. CHK010: Edge Cases.
- CHK011: FR-005, US2. CHK012: fixed: the earlier "hand-edited, no comparison" edge case let a regenerate replace hand
  edits silently; an edited head is now compared and refused ("edited since take N"), FR-001, FR-005, plan case `edited`.
- CHK013: FR-007, plan Design. CHK014: Assumptions, plan (host test switch). CHK015: plan Tests. CHK016: Assumptions,
  AC table.
