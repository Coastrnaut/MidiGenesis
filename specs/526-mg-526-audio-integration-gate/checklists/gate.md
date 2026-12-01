# Audio Integration Gate Requirements Checklist: MG-526 Audio integration gate

**Purpose**: Reviewer-owned requirements-quality review of the phase gate (renderer evidence, honesty labels, invariants, device loss)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer (lead) judged the requirement-quality criterion satisfied; it does not mean
the implementation is done. Generated unchecked; `/speckit-implement` reads but never toggles these markers.
Depth: standard; audience: lead reviewer at merge.

## Requirement Completeness

- [x] CHK001 - Are all five scope journeys of the autocreator entry (full-song playback, region audition, A/B, export, device loss) each mapped to at least one functional requirement? [Completeness, Spec §FR-001..FR-009]
- [x] CHK002 - Is every phase feature MG-512..MG-525 either exercised by a requirement or explicitly excluded with a reason? [Completeness, Spec §Dependency]
- [x] CHK003 - Are the exact fields of the renderer evidence (frames, rate, channels, peak, RMS, hash) specified? [Completeness, Spec §Clarifications, §Key Entities]
- [x] CHK004 - Is the owner-pending list (speaker listening, DAW import, hardware MIDI unplug, audio output device loss) enumerated in the requirements? [Completeness, Spec §FR-010]
- [x] CHK005 - Are requirements defined for the case where a SoundFont is configured versus not configured on the gate host? [Completeness, Spec §Assumptions]

## Requirement Clarity

- [x] CHK006 - Is the allowed duration difference defined from the renderer's own tail rather than an unexplained tolerance? [Clarity, Spec §SC-002, §Clarifications]
- [x] CHK007 - Are the labels ACTUAL, LOGICAL, MOCK and OWNER-PENDING defined so a reader can tell which evidence is real? [Clarity, Spec §FR-010]
- [x] CHK008 - Is "A/B switching" quantified (number of switches, expected render and cache counts)? [Clarity, Spec §FR-004, §SC-003]
- [x] CHK009 - Is "region" defined in musical terms (bar range on the tempo map) rather than seconds only? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK010 - Is the statement that the gate changes no song data consistent with the recording step (take kept, not applied)? [Consistency, Spec §NFR-003, §Clarifications]
- [x] CHK011 - Are the device-loss outcomes consistent with MG-521/MG-523's own acceptance (no automatic device switch, no sends after loss, safe reset)? [Consistency, Spec §FR-009]

## Acceptance Criteria Quality

- [x] CHK012 - Can SC-005 (exported audio preview equals transport audio) be verified objectively by an independent hash comparison? [Measurability, Spec §SC-005]
- [x] CHK013 - Is SC-004 (0 messages after loss) defined with an observable count source? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are stale-audio scenarios after a song edit covered for both the transport and the meters? [Coverage, Spec §US2, §FR-005]
- [x] CHK015 - Is the long-song streaming path required to match the whole render? [Coverage, Spec §FR-006]
- [x] CHK016 - Are keyboard-driven transport steps (MG-525 bar steps) and the spoken status text covered as part of region audition? [Coverage, Accessibility, Spec §US1]
- [x] CHK017 - Is the export-into-existing-folder case explicitly delegated to MG-524 rather than silently unspecified? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK018 - Is "no network" stated as a requirement of the gate run? [Non-Functional, Spec §NFR-001]
- [x] CHK019 - Is determinism of the fixture and the renderer required (same hash on repeated render)? [Non-Functional, Spec §NFR-002]
- [x] CHK020 - Are timings explicitly marked as measurements, not targets? [Non-Functional, Spec §NFR-002]
- [x] CHK021 - Are privacy constraints for exported files (no personal paths or credentials in exported metadata) addressed or inherited from MG-524? [Gap, Privacy]

## Dependencies and Assumptions

- [x] CHK022 - Is the dependency on the MG-521..MG-525 merge recorded with what happens if it is absent? [Dependency, Spec §Dependency, Plan]
- [x] CHK023 - Is the assumption that the oscillator renderer counts as "actual renderer evidence" justified and bounded (no listening claim)? [Assumption, Spec §Assumptions]

## Notes

- Agent note: CHK021 was a gap in the first draft; the spec's edge cases now inherit MG-524's privacy rules (exported metadata carries no personal paths). Left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; labelled ACTUAL/LOGICAL/MOCK audio gate, keyboard-equivalent arrangement, noncolour cue catalogue, token-based live contrast audit and four-scale DPI clip scan cross-checked against tests.
