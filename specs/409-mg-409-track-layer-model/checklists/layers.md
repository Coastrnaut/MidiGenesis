# Track Layer Requirements Checklist: MG-409 Track layer model

**Purpose**: Reviewer-owned unit tests for the requirements of per-track visibility, editability, order, colour and active state.
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/layers-contract.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; not implementation completion. Generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 Are all per-layer attributes and the active-layer attribute enumerated? [Completeness, Spec §FR-001]
- [x] CHK002 Are reconcile rules defined for new, existing and removed tracks? [Completeness, Spec §FR-005]
- [x] CHK003 Are all typed refusals and their triggers listed? [Completeness, data-model]
- [x] CHK004 Is the saved document's version and refusal behaviour specified? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK005 Is "independent of score mutation" made concrete (no song field read or written, no revision, no undo step)? [Clarity, Spec §FR-002, §FR-011]
- [x] CHK006 Is the rule for choosing a new active track when the active one is hidden unambiguous (direction, wrapping, none)? [Clarity, Spec §FR-004]
- [x] CHK007 Is display order vs render order (which layer is in front) stated? [Clarity, Assumptions]
- [x] CHK008 Is the colour override format specified exactly? [Clarity, Spec §FR-007]

## Requirement Consistency

- [x] CHK009 Is the layer "editable" flag clearly distinguished from the score's track lock in every section? [Consistency, Clarifications]
- [x] CHK010 Do the hidden/non-editable rules match MG-407 hit testing and drawing? [Consistency, Spec §FR-003, §FR-009]

## Acceptance Criteria Quality

- [x] CHK011 Is "survive reopen" tied to a concrete save/reload procedure? [Measurability, Spec §SC-002, Clarifications]
- [x] CHK012 Is "visibility is not mute" stated as a two-way, measurable criterion? [Measurability, Spec §SC-003]
- [x] CHK013 Is the song-unchanged criterion measurable (byte-identical serialized form over a stated number of operations)? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [x] CHK014 Are empty songs, all-hidden layers and duplicate track IDs covered? [Edge Case]
- [x] CHK015 Are stale documents (missing tracks) and newer/malformed documents covered? [Exception Flow]
- [x] CHK016 Is the locked-track-as-active case addressed? [Coverage, Clarifications]

## Non-Functional Requirements

- [x] CHK017 Is it explicit that the document carries no names, paths or user text (privacy)? [Non-Functional, plan Constitution Check]
- [x] CHK018 Is a bound on document size (layer count) stated? [Non-Functional, plan Scale]
- [x] CHK019 Are keyboard and screen-reader access to layer controls deferred to a named feature range? [Accessibility, Gap]

## Dependencies and Assumptions

- [x] CHK020 Is the future storage location (workspace view preferences) and the interim storage documented? [Dependency, Assumptions]
- [x] CHK021 Is the deferral of colour accessibility to MG-410 recorded? [Dependency, Assumptions]
- [x] CHK022 Is the predecessor divergence recorded? [Dependency, Spec header]

## Notes

- Items left unchecked for the lead (Round 3 agent rule).
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; scene/viewport/layer/palette contracts cross-checked against the oracle tests and MG-312 tokens.
