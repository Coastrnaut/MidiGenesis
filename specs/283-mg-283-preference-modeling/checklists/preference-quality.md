# Preference Modeling Requirements Quality Checklist: MG-283 Preference modeling

**Purpose**: Reviewer-owned "unit tests for the requirements" of local preference modeling (paired-comparison fit, sufficiency, genre preferences, reset/export, no upload, honesty about human data)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the implementation is complete. Generated unchecked; depth Standard; audience: lead reviewer (PR).

## Requirement Completeness

- [ ] CHK001 - Are all comparison fields, their limits and provenance values specified? [Completeness, Spec §FR-001, §Clarifications]
- [ ] CHK002 - Are all fit outputs (strengths, uncertainty, counts, convergence, connectivity, sufficiency, label) enumerated? [Completeness, Spec §FR-003..FR-005]
- [ ] CHK003 - Are reset scopes (all, per genre) and the export schema keys fully specified? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK004 - Are the sufficiency thresholds (minimum comparisons, minimum per item, connectivity, convergence) quantified? [Clarity, Spec §FR-004]
- [ ] CHK005 - Is tie handling stated precisely? [Clarity, Spec §FR-003]
- [ ] CHK006 - Is the genre bonus formula, its scale and default weight specified? [Clarity, Spec §FR-006, §Clarifications]
- [ ] CHK007 - Is the uncertainty range described as approximate rather than a guaranteed confidence interval? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK008 - Are data labels consistent between the user stories, FR-005 and SC-002? [Consistency]
- [ ] CHK009 - Are error codes consistent between edge cases and FR-009? [Consistency, Spec §FR-009]

## Acceptance Criteria Quality

- [ ] CHK010 - Is the synthetic recovery criterion (items, comparisons, Kendall tau threshold, seed) objectively measurable? [Measurability, Spec §SC-001]
- [ ] CHK011 - Is an independent closed-form oracle specified for the fit? [Measurability, Spec §SC-001, §US1]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are no-data, few-data, disconnected and mixed-provenance scenarios covered? [Coverage, Spec §US1]
- [ ] CHK013 - Are perfect separation, single tie, self-comparison and size-limit cases covered? [Coverage, Spec §Edge Cases]

## Honesty, Privacy and Provenance

- [ ] CHK014 - Is it explicit that fits without user comparisons are never presented as a human preference? [Honesty, Spec §FR-005, §SC-002]
- [ ] CHK015 - Is it explicit that no human preference data are collected or reported by this feature? [Honesty, Spec §Non-Goals, §Clarifications]
- [ ] CHK016 - Is "no remote upload" defined in a verifiable way (no network code, export marker, local path only)? [Privacy, Spec §FR-007, §FR-010, §Clarifications]
- [ ] CHK017 - Is the model source (S039) cited with its verification level, and is no unverified source introduced? [Provenance, Plan §research]

## Dependencies and Regression

- [ ] CHK018 - Is MG-094 preference learning and the MG-093 session format required to stay unchanged? [Regression, Spec §FR-010]
- [ ] CHK019 - Is the evidence for native gates (red log, feature-check log) specified? [Traceability, Plan §Constitution Check]

## Notes

- Reviewer-owned; `/speckit-implement` reads but never toggles these markers.
