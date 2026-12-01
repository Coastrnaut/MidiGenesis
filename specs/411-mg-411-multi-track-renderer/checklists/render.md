# Multi-track Render Requirements Checklist: MG-411 Multi-track renderer

**Purpose**: Reviewer audit of the requirements quality for multi-track rendering, layering and note identity
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is complete. Generated unchecked for the lead.

## Requirement Completeness

- [ ] CHK001 - Is the stacking order of context tracks relative to the layer list defined unambiguously (which end is the back)? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK002 - Are the attributes of a drawn-note identity (note, track, layer, rectangle, paint order) all specified? [Completeness, Spec §FR-004]
- [ ] CHK003 - Is the content and format of the committed scene fixture specified well enough to be regenerated and reviewed? [Completeness, Spec §FR-006, data-model]
- [ ] CHK004 - Is the expected pixel colour defined for each case (active covers, context only, background)? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK005 - Is "front-most drawn note at a pixel" defined with the pixel-edge convention used for drawing and hit testing? [Clarity, Spec §FR-005]
- [ ] CHK006 - Is "within a track's run" for batch merging defined precisely enough to bound the command count? [Clarity, Spec §NFR-002]

## Requirement Consistency

- [ ] CHK007 - Is FR-002 (stacking independent of style) consistent with the MG-407 contract statement of one batch per (layer, kind, style), and is the change recorded? [Consistency, Conflict]
- [ ] CHK008 - Do the identity requirements agree with MG-407 hit-testing order (active first, then front to back)? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [ ] CHK009 - Are SC-001..SC-004 measurable with pass/fail thresholds that need no human judgement? [Measurability, Spec §SC]
- [ ] CHK010 - Is the pixel fixture specified as offscreen rendering, without implying a screenshot of the running application? [Clarity, Assumption]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Are hidden, missing and absent-from-order layers and the hidden active layer covered? [Coverage, Spec §Edge Cases]
- [ ] CHK012 - Are same-track overlapping notes and partly offscreen notes addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 - Is the empty-song case specified? [Edge Case]

## Non-Functional, Safety and Invariants

- [ ] CHK014 - Is it stated that rendering and applying layer settings never modify the song, create revisions or persist data (lock/revision invariants untouched)? [Coverage, Spec §FR-008, §NFR-003]
- [ ] CHK015 - Is the absence of network access and file writes stated for the renderer? [Coverage, Spec §NFR-003]
- [ ] CHK016 - Is the Qt-free core boundary stated for identity and fixture logic? [Coverage, Spec §NFR-001]
- [ ] CHK017 - Is regression coverage of MG-407..MG-410 and the old single-track roll required? [Coverage, Spec §FR-009]
- [ ] CHK018 - Is keyboard access explicitly out of scope here (no interaction added) and deferred to the editing features? [Gap, Non-goals]
- [ ] CHK019 - Is the accessible equivalent of note identity (for the later note list) traceable to this identity data? [Traceability, Gap]

## Dependencies and Evidence

- [ ] CHK020 - Are the research sources and their limits recorded (S501, S426) without treating product manuals as usability evidence? [Assumption, Traceability]
- [ ] CHK021 - Is the evidence to be recorded (red-phase log, verification log with commands and revision) specified? [Completeness]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
