# Analysis Requirements Quality Checklist: MG-2413 development views

**Purpose**: Validate the requirements for determinism, unknown handling, planted-fault coverage and the no-registry-change constraint
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 - Are all five MG-267 metrics named as the rows of the seed table, with their order? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the error codes for an invalid take set (count and label) defined with their triggering conditions? [Completeness, Spec §FR-001]
- [x] CHK003 - Are all four refine outcomes defined with the conditions that select each? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK004 - Is "seed sensitive" defined by a numeric tolerance and by the change of known state? [Clarity, Spec §FR-001]
- [x] CHK005 - Is "above its shuffled copy" defined with an exact comparison and tie-break? [Clarity, Spec §Edge Cases]
- [x] CHK006 - Is the rhythmic window equality rule stated (exact ticks, no tolerance)? [Clarity, Spec §Clarifications]

## Determinism

- [x] CHK007 - Is the shuffle's seed, generator and identity fallback fully specified so two machines produce the same copy? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is it stated which note attributes the shuffle keeps and which it replaces? [Completeness, Spec §Clarifications]

## Unknown Handling

- [x] CHK009 - Is it specified that unknown values stay unknown (never zero) in values, changes and ranges? [Coverage, Spec §US1]
- [x] CHK010 - Is the unknown rule for both novelties tied to the MG-267 window rule? [Consistency, Spec §FR-002]
- [x] CHK011 - Is the refine outcome defined when a development metric is unknown? [Edge Case, Spec §US3]

## Planted-Fault Coverage

- [x] CHK012 - Does each AC name the MG-267-reverted state its planted test applies? [Traceability, Spec §Clarifications]
- [x] CHK013 - Is the expected result of each planted test (the oracle rejects it) stated? [Measurability, Spec §FR-005]

## No-Registry-Change Constraint

- [x] CHK014 - Is it stated that no registry row, metric value, normalisation or text changes? [Completeness, Spec §FR-004]
- [x] CHK015 - Is a measurable outcome given for the unchanged registry count and values? [Measurability, Spec §SC-004]
- [x] CHK016 - Is it stated that melodic novelty reuses the registered value rather than redefining it? [Consistency, Spec §FR-002]

## Scope

- [x] CHK017 - Are the excluded surfaces (studio window, refine CLI wiring) named as out of scope? [Assumption, Spec §Assumptions]
- [x] CHK018 - Is the non-goal of quality judgement stated? [Assumption, Spec §Assumptions]
