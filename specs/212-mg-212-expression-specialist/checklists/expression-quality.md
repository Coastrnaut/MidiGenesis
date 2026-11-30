# Expression Specialist Requirements Quality Checklist: MG-212

**Purpose**: Reviewer-owned unit tests for the MG-212 requirements (no arbitrary jitter, deterministic bounded application, articulation, phrasing, velocity and timing curves, locks, offline default, provenance, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the implementation is complete. Generated unchecked; `/speckit-implement` reads but never toggles these markers.

## Requirement Completeness

- [x] CHK001 - Are all review findings (velocity jitter, timing jitter, flat dynamics, clipping) enumerated with codes, severities and thresholds? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 - Is every shape given an exact formula, including which note properties it may change? [Completeness, Clarifications]
- [x] CHK003 - Are the limits and defaults for depth and maximum shift stated? [Completeness, Clarifications]
- [x] CHK004 - Are the refusal codes for every error path specified? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK005 - Is "arbitrary jitter" defined so a regular accent pattern is provably excluded? [Clarity, Clarifications]
- [x] CHK006 - Is "bounded" quantified against a stated reference (the pre-shaping mean, the original onset)? [Clarity, Spec §FR-003]
- [x] CHK007 - Is "deterministic" stated to include seed independence? [Clarity, Spec §FR-002, §SC-003]
- [x] CHK008 - Is the shaped-bar (run) rule unambiguous for locked notes, locked chords and edge-crossing notes? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK009 - Is the no-jitter guarantee for velocity shapes consistent with the measure used by the review? [Consistency, Spec §FR-001, §FR-004]
- [x] CHK010 - Is the plan-revision application path consistent with the MG-202 staging path, so that approval equals the dry run? [Consistency, research.md Decision 3]

## Acceptance Criteria Quality

- [x] CHK011 - Can SC-001 be verified by an oracle that does not reuse the specialist's code? [Measurability, Spec §SC-001]
- [x] CHK012 - Is "no shape increases a jitter measure" measurable with the stated reversal rule? [Measurability, Spec §SC-002]
- [x] CHK013 - Is "notes outside the shaped bars unchanged" precise about which note properties are compared? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are short sections (fewer than 8 onsets), chords, empty shapes and fully locked sections covered? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is the case of a plan that no longer reproduces the current score outside the shaped bars specified? [Exception Flow, research.md Decision 3]
- [x] CHK016 - Is the ranking of all shapes against section energy defined, including the last section? [Alternate Flow, Clarifications]

## Non-Functional, Locks, Offline and Provenance

- [x] CHK017 - Are lock refusals, kept bars and locked-note survival stated, including after approval? [Coverage, Spec §FR-005, §US3]
- [x] CHK018 - Is the offline deterministic default stated with optional, bounded, mock-labelled commentary? [Coverage, Spec §FR-007]
- [x] CHK019 - Is it explicit that no network, credentials or spending are involved by default? [Non-Functional, Constitution II]
- [x] CHK020 - Is the candidate bound (six shapes, one compile each) stated? [Non-Functional, plan.md]
- [x] CHK021 - Are S026 and S027 cited, and is it stated that no perceptual claim or performer imitation is made? [Provenance, Spec §Assumptions]
- [x] CHK022 - Is the reason for not generating with the catalog `ex_*` strategies documented? [Dependency, Spec §Assumptions]

## Evidence and Regression

- [x] CHK023 - Are red-phase and feature-check evidence paths specified? [Traceability, plan.md]
- [x] CHK024 - Is preservation of existing Debug, Release and core-only suites an acceptance criterion? [Regression, Spec §SC-004]

## Notes

- Reviewer-owned; items intentionally left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked findings linked to bars and tracks, private dry runs plus the MG-202 lock invariant, refused locked tracks and sections, the narrowed MG-212 jitter rule and its plan-revision limitation (documented), and the fixed one-bar transition window; offline deterministic default with labelled mock provenance.
