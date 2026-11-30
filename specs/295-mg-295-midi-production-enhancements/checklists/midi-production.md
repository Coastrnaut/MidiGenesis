# MIDI Production Requirements Quality Checklist: MG-295 MIDI production enhancements

**Purpose**: Reviewer-owned "unit tests for the requirements" of MG-295 (articulation mapping, controller lanes,
per-track export, stem metadata, DAW import checklist), with emphasis on the independent MIDI parser and the actual
DAW import acceptance.
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [data-model.md](../data-model.md)

Ownership: `[x]` means a reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is complete. Generated unchecked; `/speckit-implement` reads but never changes these markers.
Defaults: depth Standard, audience PR reviewer, focus = acceptance evidence + MIDI correctness.

## Requirement Completeness

- [ ] CHK001 - Are the contents and naming of every file in the production folder specified? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK002 - Is the conductor content each per-track file must repeat listed exhaustively (tempo, meter, key, markers, title)? [Completeness, Spec §FR-002]
- [ ] CHK003 - Are all stem metadata fields and their derivation (e.g. what counts as first/last tick, whether keyswitches count as notes) defined? [Completeness, Spec §FR-009, Data model]
- [ ] CHK004 - Are the built-in articulation profiles fully specified (pitches, controller, values, lead, length, velocity)? [Completeness, Spec §FR-005, Clarifications]
- [ ] CHK005 - Are all controller-lane fields, defaults and limits specified? [Completeness, Spec §FR-007, Clarifications]
- [ ] CHK006 - Does the spec define the content of the generated DAW import checklist (which expected values it lists)? [Completeness, Spec §FR-010, US4]

## Requirement Clarity

- [ ] CHK007 - Is "only at articulation changes" unambiguous for chords and for notes with the `none` mapping? [Clarity, Spec §FR-006, Clarifications]
- [ ] CHK008 - Is linear interpolation (step positions, rounding, final value) defined precisely enough to compute expected values independently? [Clarity, Spec §US3, Clarifications]
- [ ] CHK009 - Is the keyswitch pitch naming convention stated with numbers, given DAWs differ (Ableton 60 = C3)? [Clarity, Assumptions]
- [ ] CHK010 - Is "independent MIDI reader" defined (not importing or copying the product reader or other repository parsers)? [Clarity, Spec §FR-014, Clarifications]

## Requirement Consistency

- [ ] CHK011 - Is the byte-identity requirement for default options consistent with stems sharing the full-song conductor and end? [Consistency, Spec §FR-003, Plan]
- [ ] CHK012 - Are the reserved-controller rules identical for articulation maps and lanes? [Consistency, Spec §FR-007, Data model]
- [ ] CHK013 - Are error codes and exit codes consistent between the spec, data model and CLI contract? [Consistency, Contracts]

## Acceptance Criteria Quality

- [ ] CHK014 - Is "zero mismatches" bound to an enumerated set of compared values? [Measurability, Spec §SC-001, SC-002]
- [ ] CHK015 - Is the DAW import acceptance stated so that automation can never mark it passed, with a named record and status values? [Measurability, Spec §FR-015, SC-006, Data model]
- [ ] CHK016 - Is preservation of historical MIDI fixture hashes measurable (which fixtures/tests)? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [ ] CHK017 - Are failure paths (existing destination, unwritable folder, invalid inputs) required to leave no partial output? [Coverage, Spec §FR-001, Edge Cases]
- [ ] CHK018 - Are percussion-channel tracks, empty tracks, muted tracks and duplicate names covered? [Coverage, Spec §US1, US2, Edge Cases]
- [ ] CHK019 - Are keyswitches at tick 0 and overlapping same-pitch keyswitches covered? [Edge Case, Clarifications]
- [ ] CHK020 - Are conflicts between lanes, existing controller events and cc-mode articulations defined? [Edge Case, Spec §US3, Data model]
- [ ] CHK021 - Are oversized inputs and event-count limits quantified? [Edge Case, Clarifications]

## Non-Functional, Locks, Offline and Licensing

- [ ] CHK022 - Is it explicit that the export never mutates the project, so track/chord/note locks are unaffected? [Lock invariants, Spec §FR-011]
- [ ] CHK023 - Is the offline guarantee (no network, no downloads) stated for core, CLI and studio paths? [Offline, Spec §FR-016]
- [ ] CHK024 - Is the Qt-free core boundary stated, with the GUI limited to one action? [Dependency, Spec §FR-013, FR-016]
- [ ] CHK025 - Are provenance constraints stated (no copied music, no vendor articulation sets, RP-001 not committed, sources registered)? [License, Non-goals, Research]
- [ ] CHK026 - Is a performance bound stated for typical exports? [Non-Functional, Plan]

## Dependencies, Evidence and Regression

- [ ] CHK027 - Is the dependency on MG-294 and the reuse of the existing writer documented? [Dependency, Assumptions]
- [ ] CHK028 - Are evidence artifacts (red phase, builds, targeted tests, core-only build, oracle output, DAW record) enumerated? [Traceability, Plan, Quickstart]
- [ ] CHK029 - Is the location of the DAW sample exports specified as outside the repository? [Traceability, Clarifications]
- [ ] CHK030 - Is it documented that the MG-103 bundle `tracks/` output stays unchanged and how it differs from stems? [Consistency, Research]

## Notes

- Generated 2026-11-30 by the agent; all items unchecked for the reviewer.
