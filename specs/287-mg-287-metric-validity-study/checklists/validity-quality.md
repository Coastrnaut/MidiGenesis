# Validity Requirements Quality Checklist: MG-287 Metric validity study

**Purpose**: Reviewer-owned audit of requirement quality for the metric validity study (uncertainty, failure
reporting, no invented subjective evidence, offline/provenance constraints, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is complete. Items are generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Are all four requested aspects (human correlation, inter-rater reliability, rank stability, gaming sensitivity) covered by a requirement or a blocked status? [Completeness, Spec §FR-001..FR-006]
- [x] CHK002 - Is the set of studied metrics enumerated? [Completeness, Spec §Assumptions]
- [x] CHK003 - Are the inputs of the human analysis (rating data, metric table, combination rule) specified? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK004 - Are known-groups pass/fail/inconclusive rules stated numerically before results? [Clarity, Clarifications]
- [x] CHK005 - Are invariance expectations and tolerances stated per perturbation? [Clarity, Clarifications]
- [x] CHK006 - Are the gaming flags (gameable, inflatable, resistant) defined with thresholds? [Clarity, Clarifications]
- [x] CHK007 - Is rank stability defined (cases, ranking statistic, resampling)? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK008 - Is the rater-combination rule consistent with MG-285 preregistration v2? [Consistency, Spec §FR-003]
- [x] CHK009 - Are provenance labels consistent with MG-284/MG-285? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [x] CHK010 - Are oracle agreement and synthetic recovery/null thresholds quantified? [Measurability, Spec §SC-001, §SC-002]
- [x] CHK011 - Is "report uncertainty and failure cases" translated into required report fields? [Measurability, Spec §FR-005]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are constant inputs, unknown values, tiny n and incomplete reliability designs addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Is behaviour defined when the MG-286 report is missing or malformed? [Edge Case, Spec §Edge Cases]

## Non-Functional, Honesty and Provenance

- [x] CHK014 - Does the spec forbid invented human data and require synthetic labels? [Honesty, Spec §FR-006, §SC-005]
- [x] CHK015 - Are constructed fixtures required to be original (no corpus, no copied music)? [Provenance, Spec §FR-004]
- [x] CHK016 - Is it stated that no-human checks cannot establish that metrics track listener judgements? [Assumption, Gap]

## Evidence and Regression

- [x] CHK017 - Is a reproducibility check of the committed report required? [Regression, Spec §FR-007]
- [x] CHK018 - Are the MG-273 calibration and MG-286 benchmark gates named as regressions to keep green? [Gap]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Items are for the lead reviewer.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked that no human data exist or are invented (study owner-blocked, synthetic data labelled), preregistration v2 kept as a draft with v1 byte-identical, the sealed holdout never read, metric differences reported without quality claims, and validity failures listed honestly.
