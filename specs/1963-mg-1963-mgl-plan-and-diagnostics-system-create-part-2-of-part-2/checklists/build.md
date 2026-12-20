# Build Checklist: MGL decompile keeps unequal chord splits in a bar

**Purpose**: Requirements-quality review of the decompiled harmony contract, the round trip and the edge bars
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement text meets the item; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the grid size N defined exactly (from the piece boundaries) with its cap? [Completeness, Spec §FR-001, FR-002]
- [x] CHK002 - Is every refusal case (gap, more than 16 parts, non-divisible bar) listed with its diagnostic? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the round-trip equality rule for repeated symbols stated? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK004 - Is "both chords at their beats" made concrete for the planted 3+1 bar (`C C C G`)? [Clarity, Spec §US1]
- [x] CHK005 - Is it clear that equal-split bars keep their exact current output? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK006 - Does the projection merge apply to both sides of every comparison, consistently with existing plans? [Consistency, Clarifications]
- [x] CHK007 - Are the 6/8 and 3/4 edge examples consistent with the gcd rule? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK008 - Does SC-001 name the ledger test id `mgl.decompile_two_chords`? [Measurability, Spec §SC-001]
- [x] CHK009 - Is the "existing tests unchanged" criterion bounded to named tests in the plan? [Measurability, Spec §SC-003]

## Scenario and Edge Coverage

- [x] CHK010 - Are chords spanning bar lines covered? [Coverage, Spec §Edge Cases]
- [x] CHK011 - Are locked chords addressed? [Coverage, Clarifications]

## Dependencies and Assumptions

- [x] CHK012 - Is the no-grammar-change assumption recorded with its reversible alternative? [Assumption]
- [x] CHK013 - Is the versioning record named as required output? [Dependency, Spec §FR-005]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
