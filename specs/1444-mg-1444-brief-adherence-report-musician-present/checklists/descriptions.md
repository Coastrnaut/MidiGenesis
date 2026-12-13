# Requirements Quality Checklist: recipe description check

**Purpose**: Unit tests for the MG-1444 requirements | **Created**: 2026-12-12 | **Feature**: [spec.md](../spec.md)

Ownership: `[x]` = requirement text judged adequate by the feature author (autonomous run, 2026-12-12).

## Completeness
- [x] CHK001 - Is "difference from the base preset" defined by kind (role added, dropped, changed; tempo range)? [Spec §FR-001]
- [x] CHK002 - Is how a description "names" a difference defined (whole-word role, strategy id, "min-max BPM")? [Spec §FR-002, Clarifications]
- [x] CHK003 - Is "repeats the preset text" defined (whole preset description contained)? [Spec §FR-003, Clarifications]
- [x] CHK004 - Are the finding codes and field paths stated for both the single and the catalogue check? [Spec §FR-002..FR-004]

## Clarity and consistency
- [x] CHK005 - Is it explicit that pitch ranges and form do not count, and why? [Spec §Assumptions, Research R1]
- [x] CHK006 - Is the change to built-in texts bounded (which recipes, which fields stay, version)? [Spec §FR-005, Assumptions]
- [x] CHK007 - Is the relation to `validateRecipe` stated so existing documents are not refused? [Spec §FR-006]

## Measurability and coverage
- [x] CHK008 - Does each scenario name a fixture and an observable finding? [Spec §US1]
- [x] CHK009 - Is the AC-1 planted failure (copied preset text) a scenario? [Spec §US1/AC2]
- [x] CHK010 - Are the no-difference recipe and the unknown preset covered? [Spec §Edge Cases]
- [x] CHK011 - Is "composed song unchanged" stated as a success criterion? [Spec §SC-003]

## Dependencies
- [x] CHK012 - Are the audit-row request and the "written, not run" status recorded? [Spec §Dependencies, Assumptions; Plan]

## Notes
- All 12 items met as written after the clarify step; no spec change needed at this step.
