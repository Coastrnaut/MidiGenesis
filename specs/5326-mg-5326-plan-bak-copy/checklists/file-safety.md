# File Safety Checklist: A plan that is replaced leaves a copy (PLAN.bak)

**Purpose**: Judge whether the requirements say completely and clearly what happens to the four files in every case
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

**Ownership**: a box is ticked only by a reader who didn't write this, with a report as the source (TICK-RULE.md). A tick judges the text, not the program.

## Requirement Completeness

- [ ] CHK001 Is the content of the plan, the project and both copies given for every way a save can end? [Completeness, data-model.md]
- [ ] CHK002 Is it said for which plans a copy is made: the one that was read, another one, a new one, an unchanged one? [Completeness, Spec §FR-001, §User Story 1]
- [ ] CHK003 Is it said what happens to an older copy, and that it is lost with the next change? [Completeness, Spec §FR-008, §Edge Cases]

## Requirement Clarity

- [ ] CHK004 Is it clear when a note names the copy and when nothing is said? [Clarity, Spec §FR-002, §Clarifications]
- [ ] CHK005 Is "as before" defined for the copies, too? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK006 Do the requirements agree with MG-5271's promise for the two files, and is the one sentence named that no longer holds? [Consistency, Spec §FR-006, §Assumptions]
- [ ] CHK007 Do the checks of names treat the plan's copy as the project's copy is treated? [Consistency, Spec §FR-005]

## Scenario and Edge Case Coverage

- [ ] CHK008 Are a stop in the middle, and the next command after it, covered for the plan's copy? [Coverage, Spec §User Story 2]
- [ ] CHK009 Is the case covered in which the plan can't be put back, and is the copy's fate then given? [Coverage, data-model.md]
- [ ] CHK010 Is the older copy that can't be read or replaced covered, with an exit code? [Coverage, Spec §FR-004]
- [ ] CHK011 Is the stop between copy and plan named as a limit? [Coverage, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK012 Can both success criteria be measured, each with a fault that must turn a test red? [Measurability, Spec §SC-001, §SC-002]

## Scope

- [ ] CHK013 Is the judgement on keeping the comments written down, with what is known and what is guessed kept apart? [Traceability, research.md]
