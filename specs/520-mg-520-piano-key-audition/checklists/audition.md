# Audition Requirements Quality Checklist: MG-520 Piano key audition

**Purpose**: Reviewer audit of the requirements quality for key audition (stop paths, no stuck notes, instrument choice, keyboard access) and the program-box lock fix
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean implementation is complete. Items are generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 Are all stop paths enumerated (release, focus loss, hide, Escape, deactivation, other owner, destruction)? [Completeness, Spec §FR-002, §FR-003]
- [x] CHK002 Is a maximum audition length specified so a lost stop signal cannot hold a note indefinitely? [Completeness, Spec §FR-004]
- [x] CHK003 Is the instrument choice defined for every case (active track, no track, drums, unavailable source)? [Completeness, Spec §FR-001, §Edge Cases]
- [x] CHK004 Is the lock rule for the track panel program box specified, with the refusal reason and undo behaviour? [Completeness, Spec §FR-008, §US4]

## Requirement Clarity

- [x] CHK005 Is "no stuck notes" defined measurably (transport not playing the audition and the next read silent)? [Clarity, Spec §SC-001]
- [x] CHK006 Is the y-to-pitch mapping defined for both rolls? [Clarity, Spec §FR-005]
- [x] CHK007 Is auto-repeat behaviour for held keyboard keys specified? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK008 Is the audition's use of the single transport owner consistent with MG-512 and MG-515? [Consistency, Spec §Clarifications]
- [x] CHK009 Is "auditioning is allowed on locked tracks" consistent with the lock fix that refuses program edits? [Consistency, Spec §Edge Cases, §US4]

## Acceptance Criteria Quality

- [x] CHK010 Are SC-001..SC-003 verifiable without an audio device? [Measurability, Spec §Success Criteria]

## Scenario and Edge Case Coverage

- [x] CHK011 Are dragging between keys and clicks outside the 0..127 pitch range covered? [Coverage, Spec §US1, §Edge Cases]
- [x] CHK012 Is behaviour during song playback defined (preemption, no re-render on resume)? [Coverage, Spec §Edge Cases]

## Invariants, Accessibility and Evidence

- [x] CHK013 Is it explicit that auditioning never changes the song or the undo history? [Completeness, Spec §FR-007, §SC-003]
- [x] CHK014 Are the accessible name, the description of the focused key and a non-colour focus cue specified? [Coverage, Spec §US3, §FR-006]
- [x] CHK015 Is it stated that the audition makes no network access, and that real speaker checks are owner-pending? [Assumption, Spec §Assumptions, Gap]
- [x] CHK016 Is the remaining channel-box lock gap documented as out of scope rather than silently left? [Gap, Spec §Clarifications]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Agent note: CHK015 was a gap (network). The audition is local rendering only, through the existing offline transport, so no requirement change is needed. Boxes remain for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; measured-only meters, bounded keyed cache, worker streaming with underrun counts and stuck-note-free audition cross-checked against tests.
