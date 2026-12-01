# Coordinate Mapping Requirements Checklist: MG-408 Viewport coordinates

**Purpose**: Reviewer-owned unit tests for the requirements of the tick/pitch <-> pixel mapping, its inverse, zoom, grids and bounds.
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/viewport-contract.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; not implementation completion. Generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 Is the forward mapping stated as an exact formula for both axes? [Completeness, Spec §FR-002, §FR-005]
- [x] CHK002 Are both inverse notions (pixel span and tick under a pixel) defined, including empty spans when zoomed in? [Completeness, Spec §FR-003]
- [x] CHK003 Are all viewport bounds and their error codes enumerated? [Completeness, Spec §FR-007, data-model]
- [x] CHK004 Is the behaviour for positions outside the tick domain specified for both mapping and scene? [Completeness, Spec §FR-008, §FR-011]

## Requirement Clarity

- [x] CHK005 Is "exact" defined as integer arithmetic with no floating-point participation? [Clarity, Spec §FR-001]
- [x] CHK006 Is "keeps the music under the pointer" defined precisely (which tick, which pixel)? [Clarity, Spec §FR-004, Clarifications]
- [x] CHK007 Are thinning and omission thresholds for grid lines numeric? [Clarity, Spec §FR-006]
- [x] CHK008 Is "long song" quantified by a maximum position? [Clarity, Assumptions]

## Requirement Consistency

- [x] CHK009 Is the guard band in this feature the same value as MG-407's? [Consistency, Spec §FR-009]
- [x] CHK010 Are the pitch-row conventions (pitch 127 at the top, values outside 0..127 reported) consistent with MG-407 hit testing? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [x] CHK011 Are round-trip sample sizes and the independent oracle stated so results are reproducible? [Measurability, Spec §SC-001, Clarifications]
- [x] CHK012 Is the overview -> detail -> overview restoration criterion restricted to the zoom conditions under which it can hold? [Measurability, Spec §US2/AC2]
- [x] CHK013 Is the variable-meter criterion tied to specific meter changes and zoom count? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK014 Are negative scroll positions and positions left of tick 0 covered? [Edge Case]
- [x] CHK015 Are bars beyond the last meter change and a meter change on the first visible bar covered? [Edge Case]
- [x] CHK016 Is the refusal path for invalid viewports defined (previous viewport kept, clamp helper)? [Exception Flow, Clarifications]

## Non-Functional Requirements

- [x] CHK017 Is independence from the device pixel ratio stated as a requirement? [Non-Functional, Spec §FR-010]
- [x] CHK018 Is arithmetic overflow ruled out by stated bounds (intermediate products below 2^63)? [Non-Functional, Assumptions]
- [x] CHK019 Is the absence of persistence, network and privacy surface explicit? [Non-Functional, Clarifications]
- [x] CHK020 Is grid line count bounded by a stated formula? [Non-Functional, Spec §SC-004]

## Dependencies and Assumptions

- [x] CHK021 Is the dependency on the song's meter map (and its integer bar index range) documented? [Dependency, plan Constraints]
- [x] CHK022 Is deferral of snap and tuplets to later features recorded? [Assumption]
- [x] CHK023 Is the predecessor divergence (built ahead of MG-392..406) recorded? [Dependency, Spec header]

## Notes

- Items left unchecked for the lead (Round 3 agent rule).
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; scene/viewport/layer/palette contracts cross-checked against the oracle tests and MG-312 tokens.
