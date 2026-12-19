# Requirements Quality Checklist: sonata sections from the af_sonata engine

**Purpose**: Unit tests for the requirements of MG-1464 (role table, home/dominant, default outputs, fallback, edges)
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean code is done.
Reviewed by the slot agent against spec.md, plan.md and contracts/sonata-plan.md before analyze.

## Requirement Completeness

- [x] CHK001 - Does the role table give a statement for every section label of the classical_sonata_allegro template? [Completeness, Spec §FR-002]
- [x] CHK002 - Is the behaviour for labels outside the role table defined? [Completeness, Spec §Edge Cases]
- [x] CHK003 - Is the recognition rule for a sonata form stated as an exact label set? [Completeness, Spec §FR-001]
- [x] CHK004 - Is the fallback when the plan cannot be realised specified, including its report? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 - Are "home" and "dominant" defined in measurable terms (scale steps)? [Clarity, Spec §Key Entities, Assumptions]
- [x] CHK006 - Is the transition's rise defined numerically for any section length? [Clarity, Spec §FR-002]
- [x] CHK007 - Is it clear that one theme pair serves the whole song and where it comes from? [Clarity, Spec §FR-002, Clarifications]
- [x] CHK008 - Is "three plain blocks" (the behaviour being replaced) defined? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK009 - Do the acceptance scenarios agree with the role table (theme 2 four steps up in the exposition, at home in the recapitulation)? [Consistency, Spec §User Story 1, FR-002]
- [x] CHK010 - Are the contract's errors and recognition rule consistent with the spec? [Consistency, contracts/sonata-plan.md]

## Acceptance Criteria Quality

- [x] CHK011 - Are the success criteria exact (100% of notes, exact step distance, identical rhythm)? [Measurability, Spec §SC-001..SC-003]

## Default Output Preservation

- [x] CHK012 - Is it required that every other use of the engine keeps its exact previous output? [Spec §FR-004, SC-003]
- [x] CHK013 - Is it stated that later per-section steps (velocity, tension, guards, role filtering) are unchanged? [Spec §Clarifications]

## Edge Case Coverage

- [x] CHK014 - Are one-bar transition and one-bar retransition sections defined? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is the split of exposition_repeat into its roles defined, including the exact-repeat case? [Edge Case, Spec §Edge Cases, Clarifications]
- [x] CHK016 - Are silent sections (part not in the section's role list) addressed? [Edge Case, Spec §Edge Cases]

## Notes

- CHK014 was a gap on first review (only the transition was covered); fixed by adding "a one-bar retransition is at
  home" to the spec's edge cases.
