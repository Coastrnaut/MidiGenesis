# Plan tempo beat Checklist: MG-3384 Tempo keeps its beat unit

**Purpose**: Requirements quality for the plan's beat-unit field, stored-plan replay, elapsed-time checks and planted faults
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Are all three recorded values (unit, number as written, written text) named with their rules? [Completeness, Spec §FR-001, data-model.md]
- [x] CHK002 - Is the case where the unit is a quarter (nothing recorded) stated? [Completeness, Spec §FR-001]
- [x] CHK003 - Is the behaviour for a saved plan without the field (old route) stated? [Completeness, Spec §FR-002]

## Requirement Clarity

- [x] CHK004 - Is "disagrees with the plan tempo" quantified with a tolerance and the clamp limits? [Clarity, Spec §FR-003]
- [x] CHK005 - Are the elapsed-time tolerances (1 ms, one tick per bar) stated for each artifact? [Clarity, Spec §FR-004, §FR-005]

## Scenario and Edge Coverage

- [x] CHK006 - Are both planted faults of the draft (72 quarters; re-import off by more than one tick) named as failing fixtures? [Coverage, Spec §FR-006]
- [x] CHK007 - Are ranges, clamped tempos and other note values (half note) covered? [Edge Case, Spec Edge Cases]
- [x] CHK008 - Is a model-made plan carrying the field covered? [Edge Case, Spec Edge Cases]

## Consistency and Constraints

- [x] CHK009 - Is it consistent that the song bytes do not change (provenance only) across the Assumptions and FR-004? [Consistency]
- [x] CHK010 - Are the no-send rule and the tempo-word boundary (MG-1405) stated? [Constraint, Spec §FR-007]
- [x] CHK011 - Is the golden-file impact stated (none, with the evidence)? [Assumption, plan.md Constitution Check]

## Notes

- `/speckit-implement` reads this state; it does not change markers.
