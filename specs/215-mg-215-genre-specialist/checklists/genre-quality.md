# Genre Specialist Requirements Quality Checklist: MG-215

**Purpose**: Reviewer-owned unit tests for the MG-215 requirements (explicit style targets, transparent exceptions, profile selection, adaptation, no artist imitation, locks, offline default, provenance, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the implementation is complete. Generated unchecked; `/speckit-implement` reads but never toggles these markers.

## Requirement Completeness

- [ ] CHK001 - Is every explicit style target kind (tempo, meter, key mode, harmonic rhythm, roles, engines, metric conventions) enumerated with its expected and measured value? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK002 - Are all four target statuses (met, missed, excepted, unknown) defined with the condition for each? [Completeness, Spec §FR-001]
- [ ] CHK003 - Are all exception fields (target, reason, owner, origin) and both origins (request, intent) specified? [Completeness, Spec §FR-003]
- [ ] CHK004 - Are refusal codes specified for unknown profiles, artist references, reasonless or unknown-target exceptions and infeasible adaptation? [Completeness, Spec §US1, §US3, §US5]

## Requirement Clarity

- [ ] CHK005 - Is the profile-to-metric-style mapping unambiguous, including profiles with no metric style? [Clarity, Clarifications]
- [ ] CHK006 - Is the selection order (request, intent, best match) and the ranking score formula, including ties, stated? [Clarity, Spec §FR-002]
- [ ] CHK007 - Is "conflicts with the profile" defined for hard tempo, metre and key constraints? [Clarity, Clarifications]
- [ ] CHK008 - Is the list of phrases treated as artist or work references explicit and case-insensitive? [Clarity, Clarifications]

## Requirement Consistency

- [ ] CHK009 - Is "excepted targets are never adapted" consistent between the review, the adaptation stories and the dropped-reason list? [Consistency, Spec §FR-003, §FR-004]
- [ ] CHK010 - Are advisory targets (engines, metric conventions) consistently informational while core targets are warnings? [Consistency, Data model]

## Acceptance Criteria Quality

- [ ] CHK011 - Can every target status of SC-001 be recounted independently from the score and the catalog profile? [Measurability, Spec §SC-001]
- [ ] CHK012 - Is SC-002 measurable from the review and candidate outputs alone? [Measurability, Spec §SC-002]
- [ ] CHK013 - Is the unchanged-region requirement of SC-003 defined per candidate kind (tempo: every note; engine: other tracks)? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK014 - Are scores without chords, with several tempi, with section override engines and with locked tracks covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 - Is the behaviour defined when a `genre` intent constraint names no catalog profile? [Exception Flow, Spec §US2]
- [ ] CHK016 - Are metre, key, harmonic rhythm, metric ranges and missing roles explicitly out of scope for adaptation, with a stated owner? [Scope, Spec §US4]

## Non-Functional, Locks, Offline, Imitation and Provenance

- [ ] CHK017 - Are lock skips and locked-note survival stated for both candidate kinds? [Coverage, Spec §US6, §FR-005]
- [ ] CHK018 - Is the offline deterministic default stated, with optional, bounded, mock-labelled commentary and artist filtering? [Coverage, Spec §FR-008, §US5]
- [ ] CHK019 - Is it stated that profiles and outputs never name an artist or work and that no authenticity or quality claim is made? [Imitation, Spec §FR-006, §Assumptions]
- [ ] CHK020 - Are S018 and S020 cited and the uncalibrated status of metric ranges stated? [Provenance, Spec §Assumptions]
- [ ] CHK021 - Is the candidate bound (1..8) quantified? [Non-Functional, Spec §FR-007]

## Evidence and Regression

- [ ] CHK022 - Are red-phase and feature-check evidence paths specified? [Traceability, plan.md]
- [ ] CHK023 - Is preservation of existing Debug, Release and core-only suites an acceptance criterion? [Regression, Spec §SC-004]

## Notes

- Reviewer-owned; items intentionally left unchecked for the lead.
