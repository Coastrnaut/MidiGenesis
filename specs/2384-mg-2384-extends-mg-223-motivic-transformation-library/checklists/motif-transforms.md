# Motif Transforms Checklist: MG-2384

**Purpose**: Requirements-quality review of the masking, inversion, retrograde and builder-alias requirements
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the item; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 - Is the lock behaviour stated separately for each of the three operations (keep, refuse)? [Completeness, Spec §FR-002, §FR-004]
- [x] CHK002 - Is every refusal reason code named for each operation (invalid figure, wrong mask size, empty mask, locked, bad axis)? [Completeness, Spec §FR-005, §FR-002]
- [x] CHK003 - Are all 17 builders the alias list must cover named by family and count? [Completeness, Spec §FR-006]
- [x] CHK004 - Is the failure for an unknown word named? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 - Is the inversion formula given exactly (2 x axis - d) with the axis range? [Clarity, Spec §FR-002]
- [x] CHK006 - Is the retrograde formula given exactly (span - onset - duration) and what travels with each note? [Clarity, Spec §FR-003]
- [x] CHK007 - Is "masking" defined as removal of notes with the span kept, not as silencing velocity? [Clarity, Spec §FR-001]
- [x] CHK008 - Is the word normalisation (case, spaces, hyphens, underscores) stated precisely? [Clarity, Spec §FR-007]

## Requirement Consistency

- [x] CHK009 - Is inversion's lock rule consistent with MG-223's pitch transforms (locked degrees kept) and retrograde's with its time transforms (refused)? [Consistency, Spec §User Story 1]
- [x] CHK010 - Do the acceptance scenarios' expected numbers agree with the stated formulas for the reference motif? [Consistency, Spec §US1 scenarios 1-2]
- [x] CHK011 - Is the "eight forms" reading consistent between the source note, the assumptions and FR-006? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK012 - Are the identities to hold over random motifs listed one by one, with the seed count? [Measurability, Spec §SC-002]
- [x] CHK013 - Is each planted fault named so its test failing can be judged objectively? [Measurability, Spec §FR-009, §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK014 - Is a retrograde whose locked notes map onto themselves addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Are negative degrees after inversion addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Is it stated that no alias may name two builders, and that a catalogue name resolves to itself? [Coverage, Spec §FR-007]

## Dependencies and Constraints

- [x] CHK017 - Is "no catalogue, fixture or golden change" stated as a requirement, with stored songs unchanged? [Constraint, Spec §FR-008]
- [x] CHK018 - Are the exclusions (no metric registry rows, no provider, per-engine call-and-response builders out of scope) recorded? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these markers and does not change them.
