# Repair Text Checklist: Full-song repair turn names the failing place

**Purpose**: Test the quality of the requirements for the repair text, its privacy and its record
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Is the place defined by its four parts, each with the number it is counted from? [Completeness, Spec FR-003, Key Entities]
- [ ] CHK002 Is it stated what an issue without an entry, or with an entry without a valid start, is told? [Completeness, Clarifications]
- [ ] CHK003 Is it stated what the result and the resume settings hold, with and without the option? [Completeness, Spec FR-007]
- [ ] CHK004 Is the effect on the price estimate stated? [Completeness, Spec FR-008]

## Requirement Clarity

- [ ] CHK005 Is "every issue" made exact, including whether the 20-line cut applies? [Clarity, Clarifications]
- [ ] CHK006 Is "identical in every arm" measurable? [Measurability, Spec SC-002]
- [ ] CHK007 Is it clear which draft of an attempt the lines describe? [Clarity, Clarifications]

## Requirement Consistency

- [ ] CHK008 Do the requirements keep both existing issue texts and hashes unchanged without a conflict with the new text? [Consistency, Spec FR-006]
- [ ] CHK009 Is the default the same in the option, the scenarios and the success criteria? [Consistency, Spec FR-001, US2, SC-003]

## Scenario Coverage

- [ ] CHK010 Are the refusals (wrong value, resume with another value) defined with the moment they happen? [Coverage, Spec FR-001, US2]
- [ ] CHK011 Are an answer that is not JSON and more than 20 issues covered? [Edge Case, Spec US1, Edge Cases]
- [ ] CHK012 Is the offline run covered? [Edge Case, Spec Edge Cases]

## Privacy and Scope

- [ ] CHK013 Do the requirements say that the privacy layer is unchanged, and what may not be in the text? [Privacy, Spec FR-005]
- [ ] CHK014 Is it stated that no provider is contacted by the tests? [Constraint, Spec FR-009]
- [ ] CHK015 Is the planted fault named that makes the test fail? [Acceptance, Spec SC-004]
- [ ] CHK016 Is what is left out (previous answer, MG-3818, MG-3819) written down with its reason? [Scope, Assumptions]
