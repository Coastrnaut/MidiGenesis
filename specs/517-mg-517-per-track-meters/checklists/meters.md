# Meters Requirements Quality Checklist: MG-517 Per-track meters

**Purpose**: Reviewer audit of the requirements quality for observed per-track meters (no simulated activity, logical mode labelling, regressions, invariants, privacy, accessibility, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean implementation is complete. Items are generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 Is the source of every displayed level (per-track stem render, master played buffer) specified, with no other permitted source? [Completeness, Spec §FR-001, §FR-002, §FR-005]
- [x] CHK002 Are all inactive reasons enumerated and tied to the MG-516 audibility rule? [Completeness, Spec §FR-004]
- [x] CHK003 Are the meter view states for nothing loaded, other owner, invalidated and render failure all defined? [Completeness, Spec §Edge Cases, §FR-008]
- [x] CHK004 Is the clip latch lifecycle (set, kept, cleared) fully specified? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 Is "full scale" quantified (|sample| >= 0.999) and is the stem-before-limiter versus master-after-limiter difference stated? [Clarity, Spec §Assumptions, §Clarifications]
- [x] CHK006 Are window length and refresh rate quantified and justified against a cited source? [Clarity, Spec §Clarifications]
- [x] CHK007 Is the logical-mode label wording specified precisely enough to be asserted by a test? [Clarity, Spec §FR-007]
- [x] CHK008 Is it explicit that these are sample peak/RMS level meters, not loudness meters? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK009 Are the inactive reasons consistent with the MG-516 mixer state texts? [Consistency, Spec §FR-004]
- [x] CHK010 Is "no ballistics or fall-off" consistent with the "silent during a rest" acceptance scenario? [Consistency, Spec §US1, §Clarifications]

## Acceptance Criteria Quality

- [x] CHK011 Is the 0.01 dB agreement with an independent oracle measurable from fixtures alone? [Measurability, Spec §SC-001]
- [x] CHK012 Is the memory bound (SC-005) measurable without device access? [Measurability, Spec §SC-005, §NFR-001]

## Scenario and Edge Case Coverage

- [x] CHK013 Are seek-backward and seek-forward behaviours of clip latching defined? [Coverage, Spec §Edge Cases]
- [x] CHK014 Is the behaviour defined when a track is deleted or added after the audio was loaded? [Edge Case, Spec §Edge Cases]
- [x] CHK015 Are requirements defined for the SoundFont backend where stems may not sum exactly to the mix? [Coverage, Spec §Assumptions]

## Invariants, Privacy, Network and Durability

- [x] CHK016 Is it explicit that meters never mutate the song, undo history, locks, revision or exports? [Completeness, Spec §FR-010]
- [x] CHK017 Is it explicit that no network access, persistence or telemetry is introduced? [Gap]
- [x] CHK018 Is the persistence decision (session-only, discarded with the loaded audio) documented? [Completeness, Spec §Clarifications]

## Human Control, Accessibility and Evidence

- [x] CHK019 Are keyboard access and accessible text equivalents specified for every new control and meter cell? [Coverage, Spec §FR-011]
- [x] CHK020 Is the clip indicator required to be text, not colour only? [Clarity, Spec §FR-006]
- [x] CHK021 Is the separation between automated logical-mode evidence and owner-pending device/speaker checks stated? [Assumption, Spec §Assumptions, §US4]
- [x] CHK022 Is prior regression coverage (MG-512 transport, MG-516 mixer tests) named as required to keep passing? [Gap]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Agent note: CHK017 and CHK022 were gaps; the plan states "no persistence, no network" and the tasks include the MG-512/MG-516 regression runs. Boxes remain for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; measured-only meters, bounded keyed cache, worker streaming with underrun counts and stuck-note-free audition cross-checked against tests.
