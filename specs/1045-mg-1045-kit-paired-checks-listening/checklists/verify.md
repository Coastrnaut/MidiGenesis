# Requirements Quality Checklist: Kit paired checks and listening packet (MG-1045)

**Purpose**: Unit tests for the requirements of MG-1045
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code exists.

## Product-side values

- [x] CHK001 Is the note tuple defined (fields, PPQ, channel excluded)? [Clarity, Spec FR-001]
- [x] CHK002 Is the lock set L defined, including tracks without ranges and the half-open onset rule? [Clarity, Clarifications, FR-002]
- [x] CHK003 Are P, D_lock, R_scope, E, E_max and acceptable each defined by a formula? [Gap fixed, Spec FR-002]
- [x] CHK004 Do the formulas reproduce every row of the S-2 table? [Consistency, Spec FR-002, research R3]
- [x] CHK005 Are zero-size lock set, missing locked track and import failure defined? [Edge Case, Spec Edge Cases]
- [x] CHK006 Is the round-trip pass rule quantified (a6 2026-12-10: `round_trip_ok` = S-6 validity, `reimport_equal` = all tuples equal after write and re-import)? [Measurability, Spec FR-003, SC-001]

## Independence and compare

- [x] CHK007 Is the ban on oracle includes stated and testable? [Completeness, Spec FR-004, plan boundary test]
- [x] CHK008 Is the source of expected values (hand tables, not oracle output) stated? [Clarity, Spec FR-004]
- [x] CHK009 Does compare report missing cases instead of skipping them? [Coverage, Spec FR-005, US2-3]

## Paired report

- [x] CHK010 Is the denominator defined as every planned unit, with non-ok units' values stated? [Clarity, Spec FR-006]
- [x] CHK011 Is the paired outcome named and its alternatives bounded? [Clarity, Clarifications]
- [x] CHK012 Are the exact tests and zero-difference handling defined? [Completeness, Spec FR-006, Clarifications]
- [x] CHK013 Is the planted expected p-value derivable by hand (b 6, c 1 → 0.125)? [Measurability, Spec SC-003]

## Fault checks

- [x] CHK014 Are all fault kinds enumerated and is it stated that faults do not change lock values? [Completeness, Spec FR-007]

## Listening packet

- [x] CHK015 Are neutral names, order generator and seed recording defined? [Clarity, Spec FR-008, Clarifications]
- [x] CHK016 Are the stripped MIDI events enumerated and the kept ones named? [Clarity, Clarifications, FR-008]
- [x] CHK017 Is the key location rule (outside, refusal) stated? [Completeness, Spec FR-009]
- [x] CHK018 Is the leak scan's string set and its short-string limit defined? [Gap fixed, Spec FR-009]
- [x] CHK019 Are the answer options closed and blank, with no fabricated response? [Clarity, Spec FR-008, FR-010]
- [x] CHK020 Are pair matching and pair-count bounds defined? [Edge Case, Spec FR-009]

## Dependencies

- [x] CHK021 Are MG-1037, MG-1047, MG-1044 and the G11 oracle seams named? [Dependency, Spec Assumptions]
- [x] CHK022 Is the stats source named so results trace to a parity-tested method? [Traceability, plan, research R4]

## Notes

- Fixes during review: FR-002 formulas (R_scope, E, acceptable written out), FR-009 short-string scan limit.
- `/speckit-implement` reads checklist state but does not change it.
