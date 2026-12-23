# Non-chord Class Requirements Checklist: MG-3380

**Purpose**: Review the requirements for non-chord tone classes before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/non-chord-classes.md)

`[x]` means a reviewer judged the requirement text sound; it says nothing about the implementation.

## Definitions

- [ ] CHK001 Are "step", "strong", "prepared", "previous note" and "next note" defined in measurable terms? [Clarity, Spec §FR-002, Clarifications Q1, Q3]
- [ ] CHK002 Is the rule order stated so each segment gets exactly one class? [Completeness, Spec §FR-002, research R2]
- [ ] CHK003 Is it defined which chord a resolution note is judged against? [Clarity, Spec §FR-002 item 1, Gap]
- [ ] CHK004 Is the later-segment rule (only suspension or unexplained) stated? [Clarity, Clarifications Q2]

## Classes and flags

- [ ] CHK005 Does each class have a fixed reason text and a stated resolution field? [Completeness, plan Design, data-model]
- [ ] CHK006 Is the flag rule stated for every class, and the per-track counts defined with all keys? [Completeness, Spec §FR-003, §FR-004]
- [ ] CHK007 Are "accented" passing and neighbour tones defined? [Clarity, Spec §FR-002 items 2-3]
- [ ] CHK008 Are the unclassified common-practice figures named as out of scope with their outcome? [Scope, Assumptions, research R1]

## Edge cases and consistency

- [ ] CHK009 Are missing neighbours, overlapping notes, uncovered segments, chord tones and unresolved suspensions defined, consistently across spec, data-model and plan? [Edge Case, Consistency, Edge Cases, data-model]
- [ ] CHK010 Is it stated that MG-3375's fields and the default output do not change, and that MCP gives the same keys? [Consistency, Spec §FR-005, §FR-006]

## Fixtures and scope

- [ ] CHK011 Are fixtures A, B, the walking bass and the root-fifth bass exact (chords, metre, pitches, beats, tensions)? [Measurability, US1, US2]
- [ ] CHK012 Are the plan's extra cases (accented, neighbour, appoggiatura, unresolved) exact enough to have one answer? [Measurability, plan Tests]
- [ ] CHK013 Are the three planted faults named with the observable that catches each? [Measurability, plan Tests]
- [ ] CHK014 Are the dependency on MG-3375, the relation to MG-1054, the no-metric-row rule and the split traced? [Dependency, Traceability, Assumptions, FR-007, plan Complexity]

## Notes

- Boxes stay open for an independent reader; the author's review notes follow the review commit.

## Author review (2026-12-22, boxes left open for the reader)

- CHK001: FR-002, Q1, Q3. CHK002: FR-002 order, R2. CHK003: fixed: the resolution is judged against the chord at the
  next note's onset (FR-002 item 1). CHK004: Q2.
- CHK005: plan Design reasons, data-model. CHK006: FR-003, FR-004. CHK007: FR-002 items 2-3. CHK008: Assumptions, R1.
- CHK009: fixed: an uncovered segment had `class` null in data-model and plan but "only non-chord segments carry
  class" in FR-001; now the key is absent on uncovered segments and chord tones everywhere.
- CHK010: FR-005, FR-006. CHK011: US1, US2 (fixture B corrected earlier). CHK012: plan Tests. CHK013: plan Tests.
  CHK014: Assumptions, FR-007, plan Complexity.
