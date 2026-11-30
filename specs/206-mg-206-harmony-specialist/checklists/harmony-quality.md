# Harmony Specialist Requirements Quality Checklist: MG-206

**Purpose**: Reviewer-owned unit tests for the MG-206 requirements (valid voicings, user locks, offline default, provenance, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the implementation is complete. Generated unchecked; `/speckit-implement` reads but never toggles these markers.

## Requirement Completeness

- [x] CHK001 - Is every rule of a "valid voicing" stated with a measurable threshold (note count, chord tones, root, spacing, register)? [Completeness, Spec §FR-002]
- [x] CHK002 - Are the tracks subject to voicing checks (roles, muted tracks, textures with fewer than two notes) explicitly defined? [Completeness, Spec §Assumptions, Clarifications]
- [x] CHK003 - Are all sources of "kept" harmony bars enumerated (locked chord occurrence, locked section, MGL lock range, repeat group)? [Completeness, Spec §FR-004]
- [x] CHK004 - Is the handling of a locked harmony track in a proposal specified? [Completeness, Spec §US3]
- [x] CHK005 - Are the contents of a modulation proposal (boundary, pivot, arrival chords, voicing style) fully specified? [Completeness, Spec §FR-008, Clarifications]

## Requirement Clarity

- [x] CHK006 - Is "notes sounding at the chord's start" defined precisely enough to be reproduced by an independent oracle? [Clarity, Clarifications]
- [x] CHK007 - Is the ranking formula, including the no-checkable-voicing case, unambiguous? [Clarity, Clarifications]
- [x] CHK008 - Are the harmonic-rhythm thresholds (faster than two per bar, slower than one per four bars) consistent with the chords-per-bar option (1..2)? [Clarity, Spec §US1, §FR-005]
- [x] CHK009 - Is "distinct" for candidates defined (chord symbols per bar compared exactly)? [Clarity, Spec §US2]

## Requirement Consistency

- [x] CHK010 - Do the lock rules for candidates (FR-004) agree with the MG-202 independent lock invariant and MGL chord-lock refusal? [Consistency, Spec §FR-004, §FR-007]
- [x] CHK011 - Is the regeneration scope (sections, tracks) consistent between FR-007 and the clarification on affected sections? [Consistency]
- [x] CHK012 - Is the role id `harmony_specialist` used consistently as the proposal author? [Consistency, Spec §US3]

## Acceptance Criteria Quality

- [x] CHK013 - Can SC-003 (100% valid voicings after approval) be measured without relying on the specialist's own checker? [Measurability, Spec §SC-003]
- [x] CHK014 - Is SC-002 (0 locked items changed) scoped to all lock kinds and to both dry runs and approvals? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are refusal codes defined for every invalid request field and for an all-locked harmony? [Coverage, Spec §Edge Cases]
- [x] CHK016 - Is the behaviour defined when every strategy's dry run fails or produces duplicates? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Are score chords that do not come from a plan harmony covered (reviewed, never revised)? [Coverage, Spec §Edge Cases]
- [x] CHK018 - Is a modulation boundary of bar 1 or beyond the harmony addressed? [Edge Case, Clarifications]

## Non-Functional, Dependencies and Provenance

- [x] CHK019 - Is the offline deterministic default stated with seed semantics for candidates? [Non-Functional, Spec §US2]
- [x] CHK020 - Are provider limits (one call, minimized symbolic payload, validated answer, fallback, mock labelling) stated by reference to the MG-203 policy? [Security, Spec §FR-009]
- [x] CHK021 - Are all loop bounds (strategies tried, findings, candidates) quantified? [Non-Functional, Spec §FR-010]
- [x] CHK022 - Are the research sources limited to the register and is the absence of copied progressions stated? [Provenance, Spec §Assumptions]
- [x] CHK023 - Is the dependency on existing catalog strategies stated without requiring changes to generator code? [Dependency, Plan §Summary]
- [x] CHK024 - Is regression evidence (Debug, Release, core-only suites) required? [Coverage, Spec §SC-004]

## Notes

- Generated for the lead reviewer; items stay unchecked until reviewed.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked findings linked to bars and tracks, dry runs of every candidate on a private copy plus the MG-202 lock invariant (approved result equals the dry run), lock-kept bars and refused locked tracks/sections, meter weight tables checked by hand for 4/4, 3/4, 6/8, 7/8 and 12/8, the documented decision that collisions on user-locked bass notes are reported but never disqualify, and the playability rule that drops drums_four_on_floor; offline and deterministic with labelled mock provenance.
