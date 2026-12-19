# Bench Requirements Quality Checklist: Whole-song zoom frame and hit check

**Purpose**: Unit tests for the requirements of MG-1296 (measurement honesty, click identity, plants, determinism, privacy)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is "whole-song zoom" defined with measurable view bounds (width, height, rows, zoom rule)? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 - Are both the cold and warm frame measurements defined, including what starts and ends a frame? [Completeness, Spec §FR-002]
- [x] CHK003 - Are all reported figures of a scene row listed? [Completeness, Spec §FR-003]
- [x] CHK004 - Is the click sample fully specified (count, grid, note centres, selection rule)? [Completeness, Spec §FR-004, Clarifications]
- [x] CHK005 - Is each of the three acceptance plants mapped to a requirement and an expected outcome? [Coverage, Spec §SC-002]

## Requirement Clarity

- [x] CHK006 - Is "independent mapping" defined so it does not reuse the view's hit index? [Clarity, Spec §FR-004]
- [x] CHK007 - Is "front-most drawn note" defined with a tie rule for overlapping rectangles? [Clarity, Spec §FR-004]
- [x] CHK008 - Is the 33 ms comparison defined on a named statistic (warm p95) with its labels? [Clarity, Spec §FR-003]
- [x] CHK009 - Is "raster" (software path) defined and the accelerated path excluded? [Clarity, Assumptions, Edge Cases]

## Requirement Consistency

- [x] CHK010 - Do the verdict rules (FR-005, FR-006) agree with the Clarification that CTest does not enforce 33 ms? [Consistency]
- [x] CHK011 - Are warm frame counts consistent between Clarifications and Assumptions? [Consistency]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are empty-pixel clicks and empty songs covered? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Is the refusal of an unknown or out-of-bounds stress case specified? [Exception Flow, Spec §Edge Cases]
- [x] CHK014 - Is the unoptimized-build behaviour of the timing comparison specified? [Coverage, Spec §US2 scenario 3]

## Non-Functional, Determinism and Privacy

- [x] CHK015 - Are determinism requirements stated (seeded cases, fixed click sample, no file reads)? [Spec §FR-007]
- [x] CHK016 - Is it stated that nothing is sent or stored and studio rendering is unchanged? [Privacy, Spec §FR-007]
- [x] CHK017 - Is the host limitation (no documented reference host) stated so no host claim is made? [Assumption, Spec §SC-003]

## Notes

- CHK007 gap fixed: FR-004 now defines front-most as painted last (active layer last). 17/17 met.
- Reviewed by the feature agent right after generation (lead brief); fixes go into spec.md or plan.md.
