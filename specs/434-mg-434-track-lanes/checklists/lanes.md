# Track Lane Requirements Checklist: MG-434 Track lanes

**Purpose**: Reviewer-owned unit tests for the requirements of coloured track lanes, state cues and synchronized selection.
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/lanes-contract.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; not implementation completion. Generated unchecked for the lead. `/speckit-implement` reads checklist state but does not modify markers.

Defaults (autonomous run): depth Standard; audience lead reviewer at merge; focus colour identity and selection synchronization.

## Requirement Completeness

- [x] CHK001 Are all lane elements (clip blocks, density thumbnail, header name, badges, description) enumerated? [Completeness, Spec §FR-001..FR-004]
- [x] CHK002 Are all selection operations and their notification rules defined (including no-op behaviour)? [Completeness, Spec §FR-005, data-model]
- [x] CHK003 Are refusal cases of the layer synchronizer listed (hidden, unknown)? [Completeness, Spec §FR-006, Clarifications]

## Requirement Clarity

- [x] CHK004 Is "colours match the piano roll" defined as equality with the roll's own colour function across themes and custom colours? [Clarity, Spec §FR-002, §SC-001]
- [x] CHK005 Is the density column's tick span and the overlap rule stated precisely, including zoom levels below one tick per pixel? [Clarity, Spec §FR-003, Clarifications]
- [x] CHK006 Is the "silent because another track is soloed" rule unambiguous? [Clarity, Spec §US2, data-model]

## Requirement Consistency

- [x] CHK007 Is selection kept distinct from visibility, editability, mute, solo and lock in every section? [Consistency, Clarifications, Spec §FR-008]
- [x] CHK008 Do the lane rules stay consistent with MG-409 (hidden layers cannot be active) instead of overriding them? [Consistency, Spec §US3/AC3]
- [x] CHK009 Is the MG-433 marker draw contract preserved by the lane additions? [Consistency, plan Constraints]

## Acceptance Criteria Quality

- [x] CHK010 Are SC-001..SC-004 each tied to an enumerated case set or operation count? [Measurability, Spec §SC]
- [x] CHK011 Is "lane selection synchronized" measurable as agreement of three states after random operations? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK012 Are no-track, empty-track, dense-lane, rejected-custom-colour and off-screen-lane cases specified? [Coverage, Spec §Edge Cases]
- [x] CHK013 Is selection behaviour after track removal specified? [Coverage, Spec §FR-009]

## Non-Functional Requirements

- [x] CHK014 Are keyboard lane selection and non-colour cues required? [Accessibility, Spec §FR-004, §FR-007]
- [x] CHK015 Is it explicit that selection is never persisted and holds no music (privacy, durability unaffected)? [Non-Functional, Assumptions]
- [x] CHK016 Is "no song change" stated and measurable for all interactions, and are toggles explicitly out of scope? [Consistency, Spec §FR-008, §SC-005, Assumptions]
- [x] CHK017 Is the absence of network/provider involvement and the core-only build requirement stated? [Non-Functional, Spec §SC-005]

## Dependencies and Assumptions

- [x] CHK018 Are dependencies on MG-407 scene, MG-409 layer model and MG-410 palette documented with the recorded divergence? [Dependency, Spec header]
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; read-only timeline model, exact boundaries, palette-matched lanes, stale-refusing range selection and shared playhead cross-checked against oracle tests.
