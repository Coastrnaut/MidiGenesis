# Import Tracks Requirements Checklist: MG-1618

**Purpose**: Unit tests for the requirements on empty tracks, part order, the all-rests refusal and unchanged MG-1603 results
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text sound; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Is "empty track" defined (no notes after ties are joined)? [Clarity, Spec §FR-001, §Clarifications]
- [x] CHK002 Is the fate of a rest-only part stated (left out, not a loss)? [Completeness, Spec §FR-002, §Clarifications]
- [x] CHK003 Is the all-rests score's refusal named by its code? [Completeness, Spec §FR-003]
- [x] CHK004 Are both sources of scores (own export, other programs) covered? [Coverage, Spec §Story 1 scenarios 1-2]

## Requirement Clarity

- [x] CHK005 Is "keep their order" defined against the part order of the score? [Clarity, Spec §FR-002]
- [x] CHK006 Are the MG-1603 results that must stay named with their numbers (F1 at least 0.99, ties joined)? [Clarity, Spec §FR-004]
- [x] CHK007 Is the test that carries the acceptance named exactly as in the ledger? [Traceability, Spec §Input]

## Requirement Consistency

- [x] CHK008 Do scenario 1 (three tracks from four) and FR-001 agree? [Consistency, Spec §FR-001]
- [x] CHK009 Does "coverage only" agree with the plan's note that a failing check is fixed in this feature? [Consistency, Spec §Assumptions]

## Scenario and Edge Coverage

- [x] CHK010 Is the rest-only part before a part with notes covered, not only after? [Edge Case, Spec §Edge Cases]
- [x] CHK011 Is a part of control changes or directions only addressed? [Edge Case, Spec §Clarifications]
- [x] CHK012 Is the planted fault for SC-002 described so it can be recognised? [Measurability, Spec §SC-002]

## Dependencies, Assumptions and Rules

- [x] CHK013 Is the dependency on MG-1603's passed test stated? [Dependency, Spec §Input]
- [x] CHK014 Are offline, no-spend, Qt-free and no-metric-row rules stated? [Assumption, Spec §Assumptions]

## Notes

- Review 2026-12-22: 14/14 ticked. Fixes: CHK005 order defined as the score's part order; CHK009 fix-in-feature stated in the
  spec; CHK010 a rest-only first part named.
