# Transition Specialist Requirements Quality Checklist: MG-213

**Purpose**: Reviewer-owned unit tests for the MG-213 requirements (boundary analysis, no out-of-range events, pickups, fills, harmonic connection, silence, locks, offline default, provenance, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the implementation is complete. Generated unchecked; `/speckit-implement` reads but never toggles these markers.

## Requirement Completeness

- [x] CHK001 - Are all boundary attributes (bar, energy change, devices, harmonic connection, crossing notes) and finding codes enumerated? [Completeness, Spec §FR-001, Data model]
- [x] CHK002 - Is every device mapped to exactly one catalog strategy, with the no-device behaviour defined? [Completeness, Clarifications]
- [x] CHK003 - Are the refusal codes for every error path specified? [Completeness, Spec §Edge Cases]
- [x] CHK004 - Is the transition window (position and length) defined, with the reason it is fixed? [Completeness, Spec §Assumptions, research.md]

## Requirement Clarity

- [x] CHK005 - Are the pickup, fill, silence and harmonic-connection detectors defined precisely enough to recompute by hand? [Clarity, Clarifications]
- [x] CHK006 - Is "out of range" defined for pitched tracks, drum tracks and the score end, with the zone it applies to? [Clarity, Clarifications]
- [x] CHK007 - Is the difference between a general pause (review) and a track dropout (candidate confirmation) stated explicitly? [Clarity, Clarifications]
- [x] CHK008 - Is the ranking formula, including devices without a detector, unambiguous? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK009 - Is "only the window changes" consistent with restoring the planned engine in the same transaction? [Consistency, Spec §FR-002]
- [x] CHK010 - Are the candidate range checks consistent with the review's out-of-range rule? [Consistency, Spec §FR-001, §FR-003]

## Acceptance Criteria Quality

- [x] CHK011 - Can SC-001 (0 out-of-range, 0 changed notes outside the window) be verified by an independent recount? [Measurability, Spec §SC-001]
- [x] CHK012 - Does SC-002 list every hand-built device and problem with its expected boundary bar? [Measurability, Spec §SC-002, quickstart]
- [x] CHK013 - Is the device confirmation of SC-003 measurable with the stated detectors? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are boundaries without chords, inactive tracks, the first section and single-section scores covered? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is behaviour defined when a section override sets the engine of the track before the boundary? [Exception Flow, Spec §US2]
- [x] CHK016 - Is the case of a locked note inside the window addressed? [Edge Case, Spec §US3]

## Non-Functional, Locks, Offline and Provenance

- [x] CHK017 - Are lock refusals and locked-note survival stated, including after approval? [Coverage, Spec §FR-005]
- [x] CHK018 - Is the offline deterministic default stated with optional, bounded, mock-labelled commentary? [Coverage, Spec §FR-007]
- [x] CHK019 - Is it explicit that no network, credentials or spending are involved by default? [Non-Functional, Constitution II]
- [x] CHK020 - Are the attempt bound and candidate limit quantified? [Non-Functional, Spec §FR-004]
- [x] CHK021 - Are S017 and S060 cited, and is it stated that no fills or patterns are copied? [Provenance, Spec §Assumptions]
- [x] CHK022 - Are tempo, key changes and cross-section form planning explicitly out of scope? [Scope, Spec §Assumptions]

## Evidence and Regression

- [x] CHK023 - Are red-phase and feature-check evidence paths specified? [Traceability, plan.md]
- [x] CHK024 - Is preservation of existing Debug, Release and core-only suites an acceptance criterion? [Regression, Spec §SC-004]

## Notes

- Reviewer-owned; items intentionally left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked findings linked to bars and tracks, private dry runs plus the MG-202 lock invariant, refused locked tracks and sections, the narrowed MG-212 jitter rule and its plan-revision limitation (documented), and the fixed one-bar transition window; offline deterministic default with labelled mock provenance.
