# Independent Critic Requirements Quality Checklist: MG-216

**Purpose**: Reviewer-owned unit tests for the MG-216 requirements (structured actionable critiques, no claim of hearing audio, independence, unknowns, locks, offline default, provenance, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the implementation is complete. Generated unchecked; `/speckit-implement` reads but never toggles these markers.

## Requirement Completeness

- [ ] CHK001 - Are all structured fields of a finding enumerated (location, measurement, severity, confidence, evidence, lock flag, role, text, suggestion)? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are the error codes for bad options, oversized context and empty scores specified? [Completeness, Spec §US1, §Edge Cases]
- [ ] CHK003 - Is the content of the basis statement and of the "no deviation" summary specified? [Completeness, Spec §US2]

## Requirement Clarity

- [ ] CHK004 - Are severity, confidence, typical value and deviation defined precisely enough to recompute? [Clarity, Clarifications]
- [ ] CHK005 - Is the listening-claim vocabulary explicit and case-insensitive? [Clarity, Clarifications]
- [ ] CHK006 - Is "independent" defined by an explicit list of what the critic may and may not read? [Clarity, Spec §FR-005]
- [ ] CHK007 - Is the lock-flag rule defined for track, bar and phrase findings? [Clarity, Clarifications]

## Requirement Consistency

- [ ] CHK008 - Is "explicit context never changes findings" consistent with passing context to a provider? [Consistency, Spec §US3, Clarifications]
- [ ] CHK009 - Are the area-to-role mapping and the MG-281 area mapping consistent? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK010 - Can SC-001 be checked by an independent recount from the notes? [Measurability, Spec §SC-001]
- [ ] CHK011 - Is SC-003 ("0 outputs claim listening") measurable with the stated detector? [Measurability, Spec §SC-003]
- [ ] CHK012 - Does SC-004 define the comparison (same score, different history) precisely? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are unlocalizable metrics, unknown global values and empty scores covered? [Edge Case, Spec §FR-003, §Edge Cases]
- [ ] CHK014 - Is the behaviour when nothing deviates (no findings) specified honestly? [Coverage, Spec §US2]
- [ ] CHK015 - Is truncation beyond the finding bound reported? [Edge Case, Spec §FR-002]

## Non-Functional, Offline and Provenance

- [ ] CHK016 - Is the offline deterministic default stated, with optional, bounded, mock-labelled commentary? [Coverage, Spec §FR-007]
- [ ] CHK017 - Is it explicit that the critic renders no audio and proposes no change? [Scope, Spec §FR-007, §Assumptions]
- [ ] CHK018 - Are the metric families' register sources cited and is it stated that no new measure is introduced? [Provenance, Spec §Assumptions]

## Evidence and Regression

- [ ] CHK019 - Are red-phase and feature-check evidence paths specified? [Traceability, plan.md]
- [ ] CHK020 - Is preservation of existing Debug, Release and core-only suites an acceptance criterion? [Regression, Spec §SC-004]

## Notes

- Reviewer-owned; items intentionally left unchecked for the lead.
