# Bench Requirements Checklist: Whole-song bench with proposal hatching and crossing notes (MG-1327)

**Purpose**: Unit tests for the measurement, reference and plant requirements of the spec and plan
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the work is built.

## Measurement Honesty

- [x] CHK001 - Is the timed span of a frame defined (start of preparation to end of drawing, overlay included)? [Clarity, Spec Clarifications, §FR-001]
- [x] CHK002 - Are the reported figures (cold, p50, p95, max, warm-frame count, 33 ms comparison) listed for both rows? [Completeness, Spec §FR-001, §SC-001]
- [x] CHK003 - Is it stated that the 33 ms target is printed and not asserted on a non-reference host? [Consistency, Spec §FR-006]
- [x] CHK004 - Is it required that the overlay row really contains marks of all three kinds? [Measurability, Spec §US1 scenario 2]

## Reference Independence

- [x] CHK005 - Is the reference for "should be drawn" required to be independent of the renderer's index and culling? [Completeness, Spec §FR-002]
- [x] CHK006 - Is "intersects the view" defined with end-exclusive rules for both edges? [Clarity, Spec Edge Cases, data-model Rules]
- [x] CHK007 - Is the matching rule for proposal marks (note id and place, both places for changed) specified? [Clarity, Spec Clarifications]
- [x] CHK008 - Is the split between `bench.missing_crossing` and `bench.missing_note` defined by a measurable onset rule? [Clarity, Spec §FR-004, data-model Rules]

## Coverage of Crossing Notes

- [x] CHK009 - Is the number and placement of checked windows specified? [Completeness, Spec Clarifications]
- [x] CHK010 - Is a window without any crossing note treated as a bench error rather than a pass? [Edge Case, Spec §FR-003]
- [x] CHK011 - Are hidden layers, notes ending at the left edge and notes starting at the right edge addressed? [Edge Case, Spec Edge Cases]

## Plant

- [x] CHK012 - Is the planted start-only culling described precisely and required to fail with a named code and example? [Completeness, Spec §FR-005, §US2 scenario 3]

## Scope and Compatibility

- [x] CHK013 - Is it stated that the shared stress fixture and MG-1296's functions and tests stay unchanged? [Consistency, Spec Edge Cases, Plan Shared with]
- [x] CHK014 - Are the excluded parts (studio window paint path, click identity) named with the reason? [Scope, Spec Assumptions, Edge Cases]
- [x] CHK015 - Is the CTest name fixed and its derivation from CAP-0041 (ledger gave none) recorded? [Traceability, Spec Input, §FR-008]
- [x] CHK016 - Is the overlap with MG-1357 and MG-1296 in names and files stated? [Consistency, Plan Shared with]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
