# Triplet Audition Requirements Quality Checklist: MG-1499

**Purpose**: Validate the requirements for the two variants, the straight beat, the side-by-side audio and refusals
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item met; it does not mean implementation is done.

## Requirement Completeness

- [ ] CHK001 - Are both variants defined with what changes and what stays as written? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 - Is "the straight beat" defined as specific parts that stay unchanged in both variants? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is the layout of the side-by-side audio (order, gap, part start times) specified? [Completeness, Spec §FR-004]
- [ ] CHK004 - Are the lead parts identified for songs with several or no lead-role parts? [Completeness, Clarifications, §FR-008]
- [ ] CHK005 - Is the behaviour for muted or soloed parts in the audition stated? [Gap]

## Requirement Clarity

- [ ] CHK006 - Is "nearest triplet position" defined unambiguously, including notes near the end of a beat and ties? [Clarity, Spec §FR-001]
- [ ] CHK007 - Are the added percussion's sound, positions and velocities quantified? [Clarity, Spec §FR-002, Clarifications]
- [ ] CHK008 - Is the passage (default, clipping, placement in time) defined? [Clarity, Edge Cases, §FR-008]

## Requirement Consistency

- [ ] CHK009 - Is the snapping rule consistent between the spec and the plan's contract? [Consistency, Spec §FR-001, contracts/triplet-audition.md]
- [ ] CHK010 - Are refusal codes consistent between the edge cases and FR-007? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK011 - Are both named failures (only one variant heard; both variants the same) measurable? [Measurability, Spec §SC-001]
- [ ] CHK012 - Is the unchanged-song guarantee measurable? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are collisions of two lead notes on one triplet position addressed with a counted outcome? [Edge Case, Edge Cases, US2]
- [ ] CHK014 - Are non-4/4 meters addressed? [Edge Case, Edge Cases]

## Dependencies & Assumptions

- [ ] CHK015 - Are the meaning of "side by side" and the use of the built-in synthesizer documented as assumptions? [Assumption, Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
