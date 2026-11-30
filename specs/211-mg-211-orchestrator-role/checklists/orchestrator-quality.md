# Orchestrator Requirements Quality Checklist: MG-211

**Purpose**: Reviewer-owned unit tests for the MG-211 requirements (role balance, instrument constraints, colour, texture, doubling, locks, offline default, provenance, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the implementation is complete. Generated unchecked; `/speckit-implement` reads but never toggles these markers.

## Requirement Completeness

- [x] CHK001 - Are all finding kinds (range, polyphony, articulation, crowded foreground, missing foreground, masking, doubling) enumerated with codes and severities? [Completeness, Spec §FR-001, §FR-002, Data model]
- [x] CHK002 - Is the instrument resolution order fully specified, including the reported source? [Completeness, Clarifications]
- [x] CHK003 - Is the role-to-layer mapping given for every track role? [Completeness, Clarifications]
- [x] CHK004 - Are the refusal codes for every error path specified? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK005 - Are masking and doubling thresholds quantified (3 semitones, 75%, at least 4 notes)? [Clarity, Clarifications]
- [x] CHK006 - Is "role balance" defined as concrete per-layer counts per section? [Clarity, Spec §FR-002]
- [x] CHK007 - Is "instrument family" for a requested instrument defined unambiguously? [Clarity, Clarifications]
- [x] CHK008 - Is the ranking formula, including the case without another foreground, unambiguous? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK009 - Is the candidate filter consistent with the review rules so a kept candidate yields no review warning for its track and section? [Consistency, Spec §FR-002, §FR-003]
- [x] CHK010 - Is it consistent that the plan INSTRUMENT name is not rewritten while the program changes, and is resolution after recolouring defined? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [x] CHK011 - Can SC-001 be verified by an oracle using literal instrument values independent of the specialist code? [Measurability, Spec §SC-001]
- [x] CHK012 - Does SC-002 define "unchanged foreground count" precisely? [Measurability, Spec §SC-002]
- [x] CHK013 - Does SC-003 list every hand-built problem kind? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are drum tracks, empty sections and plan/program disagreement covered? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is the requested-doubling alternative flow specified? [Alternate Flow, Spec §US2]
- [x] CHK016 - Is behaviour defined when no strategy supports the track role? [Exception Flow, Gap]

## Non-Functional, Locks, Offline and Provenance

- [x] CHK017 - Are lock refusal and locked-note survival requirements stated, including after approval? [Coverage, Spec §FR-005]
- [x] CHK018 - Is the offline deterministic default stated with optional, bounded, mock-labelled commentary? [Coverage, Spec §FR-007]
- [x] CHK019 - Is it explicit that no network, credentials or spending are involved by default? [Non-Functional, Constitution II]
- [x] CHK020 - Are the attempt bound and candidate limit quantified? [Non-Functional, Spec §FR-003]
- [x] CHK021 - Are S060 and S002 cited, and is the instrument table limitation (playable estimates) stated? [Provenance, Spec §Assumptions]
- [x] CHK022 - Are audio timbre, mixing and dynamics explicitly out of scope? [Scope, Spec §Assumptions]

## Evidence and Regression

- [x] CHK023 - Are red-phase and feature-check evidence paths specified? [Traceability, plan.md]
- [x] CHK024 - Is preservation of existing Debug, Release and core-only suites an acceptance criterion? [Regression, Spec §SC-004]

## Notes

- Reviewer-owned; items intentionally left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked findings linked to bars and tracks, private dry runs plus the MG-202 lock invariant, refused locked tracks and sections, the narrowed MG-212 jitter rule and its plan-revision limitation (documented), and the fixed one-bar transition window; offline deterministic default with labelled mock provenance.
