# Plan card Checklist: MG-451 Plan card

**Purpose**: Reviewer-owned requirements-quality review (plain-language plan description, advanced view equal to the canonical AST, no mutation, sources, accessibility, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the work is
implemented. Generated unchecked (autonomous run, standard depth, audience: lead reviewer).

## Requirement Completeness

- [ ] CHK001 - Are all plan elements the card must describe enumerated (sections, chords, themes, tracks, key, tempo, meter, duration)? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are the three plan sources and their notices specified? [Completeness, Spec §FR-006]
- [ ] CHK003 - Is the no-plan state specified for both the song and the brief? [Edge Case, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK004 - Is "matches canonical AST" defined by an objective equality (structural and canonical-form)? [Clarity, Spec §Clarifications]
- [ ] CHK005 - Is the duration formula precise (meter and tempo in force per bar, rounding, label)? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is the chord listing rule (harmony selection, repeats, cycling, limit) precise? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK007 - Is the preview path consistent with MG-447's brief conversion and the offline lead composer (no provider)? [Consistency, Spec §Clarifications]
- [ ] CHK008 - Is the detached-plan presentation consistent with the envelope's detach semantics (reference only)? [Consistency, Spec §Edge Cases]
- [ ] CHK009 - Is the card's read-only nature consistent with MG-452 owning plan editing? [Consistency, Spec §Non-goals]

## Acceptance Criteria Quality

- [ ] CHK010 - Are SC-001..SC-004 measurable with explicit equality and zero-change counts? [Measurability, Spec §SC]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Are planner refusals (invalid brief, imitation request) addressed? [Exception Flow, Spec §Edge Cases]
- [ ] CHK012 - Are very long plans and roman-numeral harmonies addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 - Are tempo and meter changes covered by the duration requirement? [Coverage, Spec §US1]

## Non-Functional Requirements

- [ ] CHK014 - Is "no provider contact" stated measurably for the preview? [Measurability, Spec §FR-005]
- [ ] CHK015 - Are accessible names, keyboard access and a read-only advanced view specified? [Accessibility, Spec §FR-007]
- [ ] CHK016 - Is the estimate labelled to avoid an unsupported precision claim? [Honesty, Spec §FR-002]

## Dependencies and Evidence

- [ ] CHK017 - Are the reused MGL formatter, parser and lead composer named as dependencies rather than reimplemented? [Dependency, Plan §Technical Context]
- [ ] CHK018 - Is the panel's shell integration identified as a seam for MG-402..406? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers. Items left unchecked for the lead reviewer.
