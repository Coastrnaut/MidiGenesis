# Render Architecture Requirements Checklist: MG-407 Render architecture

**Purpose**: Reviewer-owned unit tests for the requirements (completeness, clarity, consistency, coverage) of the scene, viewport, hit testing and render backend contract.
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/pianoroll-render-contract.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the implementation is complete. Generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 Are the note attributes carried by the scene fully enumerated, including stable note and track IDs and lock state? [Completeness, Spec §FR-001]
- [x] CHK002 Is the read-only nature of the scene (no mutation, no second editable score) stated as a requirement rather than an assumption? [Completeness, Spec §FR-002]
- [x] CHK003 Are all draw-list layers and their order specified? [Completeness, Spec §FR-007]
- [x] CHK004 Are the backends that must exist in this feature (raster, recording) distinguished from the hook that must only be designed (accelerated)? [Completeness, Spec §FR-009, §FR-010]
- [x] CHK005 Are typed build errors enumerated with their triggering conditions? [Completeness, Spec §FR-013, data-model]

## Requirement Clarity

- [x] CHK006 Is "exactly" in the culling query defined as no misses and no false results against a stated oracle? [Clarity, Spec §FR-003]
- [x] CHK007 Is "bounded subset" quantified (examined fraction) for a stated scene size and window? [Clarity, Spec §SC-002]
- [x] CHK008 Is the "bounded drawable range" given numerically? [Clarity, Spec §FR-008, plan Constraints]
- [x] CHK009 Is the overlap resolution order ("front-most") defined unambiguously across layers and within a layer? [Clarity, Assumptions]
- [x] CHK010 Is the resize-handle width defined including narrow notes? [Clarity, Assumptions]

## Requirement Consistency

- [x] CHK011 Do the hit-test policies in the user stories match the contract's candidate-layer rules? [Consistency, Spec §US3, contract]
- [x] CHK012 Is the division of coordinate work between MG-407 and MG-408 consistent between spec, plan and contract? [Consistency, Spec §FR-004]
- [x] CHK013 Is "hidden layers never hit" consistent with the draw list never drawing hidden layers? [Consistency, Spec §FR-006, §FR-007]

## Acceptance Criteria Quality

- [x] CHK014 Can "same scene drives raster and optional accelerated paint" be verified without a GPU, and is the verification method stated? [Measurability, Clarifications, plan Proof]
- [x] CHK015 Are the randomised-oracle sample sizes stated so the success criterion is reproducible? [Measurability, Spec §SC-001]
- [x] CHK016 Is "Qt-free core preserved" tied to an objective check (core-only configuration build and test)? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK017 Are empty songs, empty tracks, zero-duration and out-of-range notes covered? [Coverage, Edge Cases]
- [x] CHK018 Are notes starting long before the visible window covered by the query requirement? [Coverage, Edge Cases]
- [x] CHK019 Is behaviour after a failed scene build (song untouched, previous scene kept) specified? [Exception Flow, Spec §FR-013]
- [x] CHK020 Is the removed-track scenario covered for hit testing? [Coverage, Edge Cases]

## Non-Functional Requirements

- [x] CHK021 Are thread boundaries (build anywhere, paint/hit on UI thread, immutable scene) specified? [Non-Functional, Clarifications]
- [x] CHK022 Is the absence of network, persistence and privacy surface stated explicitly? [Non-Functional, Assumptions]
- [x] CHK023 Is it explicit that timing targets are not claimed by this feature and where they are measured? [Non-Functional, Assumptions]
- [x] CHK024 Are keyboard and screen-reader requirements explicitly deferred with a target feature range? [Accessibility, Assumptions]

## Dependencies and Assumptions

- [x] CHK025 Is the divergence from the MG-406 predecessor recorded with its justification? [Dependency, Spec header]
- [x] CHK026 Is the requirement that the existing single-track editor stays unchanged and its view representable stated? [Dependency, Spec §FR-011, §SC-006]
- [x] CHK027 Are lock and revision invariants (locked notes non-editable; no writes) traceable to requirements? [Traceability, Spec §FR-002, §FR-006]

## Notes

- Items left unchecked for the lead (Round 3 agent rule). `/speckit-implement` reads checklist state but does not change markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; scene/viewport/layer/palette contracts cross-checked against the oracle tests and MG-312 tokens.
