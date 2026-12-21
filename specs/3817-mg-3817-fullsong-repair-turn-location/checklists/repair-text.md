# Repair Text Checklist: Full-song repair turn names the failing place

**Purpose**: Test the quality of the requirements for the repair text, its privacy and its record
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Is the place defined by its four parts, each with the number it is counted from? [Completeness, Spec FR-003, Key Entities]
- [x] CHK002 Is it stated what an issue without an entry, or with an entry without a valid start, is told? [Completeness, Clarifications]
- [x] CHK003 Is it stated what the result and the resume settings hold, with and without the option? [Completeness, Spec FR-007]
- [x] CHK004 Is the effect on the price estimate stated? [Completeness, Spec FR-008]

## Requirement Clarity

- [x] CHK005 Is "every issue" made exact, including whether the 20-line cut applies? [Clarity, Clarifications]
- [x] CHK006 Is "identical in every arm" measurable? [Measurability, Spec SC-002]
- [x] CHK007 Is it clear which draft of an attempt the lines describe? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK008 Do the requirements keep both existing issue texts and hashes unchanged without a conflict with the new text? [Consistency, Spec FR-006]
- [x] CHK009 Is the default the same in the option, the scenarios and the success criteria? [Consistency, Spec FR-001, US2, SC-003]

## Scenario Coverage

- [x] CHK010 Are the refusals (wrong value, resume with another value) defined with the moment they happen? [Coverage, Spec FR-001, US2]
- [x] CHK011 Are an answer that is not JSON and more than 20 issues covered? [Edge Case, Spec US1, Edge Cases]
- [x] CHK012 Is the offline run covered? [Edge Case, Spec Edge Cases]

## Privacy and Scope

- [x] CHK013 Do the requirements say that the privacy layer is unchanged, and what may not be in the text? [Privacy, Spec FR-005]
- [x] CHK014 Is it stated that no provider is contacted by the tests? [Constraint, Spec FR-009]
- [x] CHK015 Is the planted fault named that makes the test fail? [Acceptance, Spec SC-004]
- [x] CHK016 Is what is left out (previous answer, MG-3818, MG-3819) written down with its reason? [Scope, Assumptions]

## Notes

- Reviewed 2026-12-21 against spec.md, plan.md and contracts/repair-turn.md. CHK004 led to FR-008, which the first draft lacked.
