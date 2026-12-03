# Requirements Quality Checklist: Harmony-aware themes

**Purpose**: Reviewer audit of the MG-620 requirements (validator warning, FOLLOW HARMONY realization, byte identity)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is done. Generated items stay unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Is the theme/loop fit condition defined for themes that are not a whole number of bars? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the warning's contents (theme, harmony, both lengths, track, hint) fully specified? [Completeness, Spec §FR-001]
- [x] CHK003 - Are both realization modes (snap, transpose) specified with their pitch rules and tie rules? [Completeness, Spec §FR-004, §FR-005]
- [x] CHK004 - Are the grammar, canonical text and JSON forms of the mode word all specified? [Completeness, Spec §FR-003]
- [x] CHK005 - Is the fate of the existing "FOLLOW is not realized" note specified for every track kind? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK006 - Is "strong beat" defined unambiguously for meters other than 4/4? [Clarity, Spec §Assumptions]
- [ ] CHK007 - Is "chord sounding at the note start" defined for notes at chord boundaries and over no chord? [Clarity, Spec §Edge Cases]
- [x] CHK008 - Is "smallest move" in transpose mode defined with a range and tie direction? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK009 - Do the validator warning and `lint.theme.loop_length` use the same fit predicate and dedupe granularity? [Consistency, Spec §FR-001, §FR-002]
- [x] CHK010 - Is the lint strong-beat rule consistent with the compiled realization for following themes? [Consistency, Spec §FR-007]
- [x] CHK011 - Is the "FOLLOW HARMONY target" meaning consistent with realization reading the sounding chords? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK012 - Is the 0.9 fit threshold tied to a reproducible measurement (seed, fixture, metric definition)? [Measurability, Spec §SC-002]
- [x] CHK013 - Is the "before" baseline (about 0.49) recorded with its measurement source? [Measurability, Spec §SC-002]
- [x] CHK014 - Is "byte-identical" bound to named pins (corpus MIDI pins, pre-repair pins, compile fixtures)? [Measurability, Spec §SC-003, §FR-008]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are engine tracks, FOLLOW TRACK, muted cells and rest-only themes addressed? [Coverage, Spec §Edge Cases]
- [x] CHK016 - Are MIDI range limits (0..127) addressed for both modes? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Is backward compatibility for harmonies named SNAP or TRANSPOSE addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK018 - Are chromatic chord roots and non-scale theme pitches addressed in transpose mode? [Coverage, Spec §FR-005]

## Invariants and Non-Functional

- [x] CHK019 - Are lock and revision invariants (locked base notes, locked tracks) stated for the realization? [Coverage, Spec §Edge Cases, Clarifications]
- [x] CHK020 - Is it stated that the feature makes no network connection and persists nothing? [Non-Functional, Spec §NFR-001, §NFR-002]
- [x] CHK021 - Is human control stated (the realization is opt-in per track and never applied automatically)? [Non-Functional, Spec §User Story 2]
- [x] CHK022 - Is keyboard access / accessibility explicitly out of scope or covered (text-only language feature)? [Gap]
- [x] CHK023 - Is privacy addressed (diagnostics contain plan names only, no user data)? [Gap]

## Dependencies and Evidence

- [x] CHK024 - Are shared-file dependencies with MG-617 and MG-619/MG-616 documented? [Dependency, Plan §Divergence notes]
- [x] CHK025 - Is the evidence required (red-phase log, measured fit, test logs) named? [Traceability, Plan §Constitution Check]
- [x] CHK026 - Is the possible change of MG-616 lint counts required to carry reasons? [Assumption, Spec §Clarifications]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
