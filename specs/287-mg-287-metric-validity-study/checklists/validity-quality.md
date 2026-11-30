# Validity Requirements Quality Checklist: MG-287 Metric validity study

**Purpose**: Reviewer-owned audit of requirement quality for the metric validity study (uncertainty, failure
reporting, no invented subjective evidence, offline/provenance constraints, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is complete. Items are generated unchecked for the lead.

## Requirement Completeness

- [ ] CHK001 - Are all four requested aspects (human correlation, inter-rater reliability, rank stability, gaming sensitivity) covered by a requirement or a blocked status? [Completeness, Spec §FR-001..FR-006]
- [ ] CHK002 - Is the set of studied metrics enumerated? [Completeness, Spec §Assumptions]
- [ ] CHK003 - Are the inputs of the human analysis (rating data, metric table, combination rule) specified? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK004 - Are known-groups pass/fail/inconclusive rules stated numerically before results? [Clarity, Clarifications]
- [ ] CHK005 - Are invariance expectations and tolerances stated per perturbation? [Clarity, Clarifications]
- [ ] CHK006 - Are the gaming flags (gameable, inflatable, resistant) defined with thresholds? [Clarity, Clarifications]
- [ ] CHK007 - Is rank stability defined (cases, ranking statistic, resampling)? [Clarity, Clarifications]

## Requirement Consistency

- [ ] CHK008 - Is the rater-combination rule consistent with MG-285 preregistration v2? [Consistency, Spec §FR-003]
- [ ] CHK009 - Are provenance labels consistent with MG-284/MG-285? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [ ] CHK010 - Are oracle agreement and synthetic recovery/null thresholds quantified? [Measurability, Spec §SC-001, §SC-002]
- [ ] CHK011 - Is "report uncertainty and failure cases" translated into required report fields? [Measurability, Spec §FR-005]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are constant inputs, unknown values, tiny n and incomplete reliability designs addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 - Is behaviour defined when the MG-286 report is missing or malformed? [Edge Case, Spec §Edge Cases]

## Non-Functional, Honesty and Provenance

- [ ] CHK014 - Does the spec forbid invented human data and require synthetic labels? [Honesty, Spec §FR-006, §SC-005]
- [ ] CHK015 - Are constructed fixtures required to be original (no corpus, no copied music)? [Provenance, Spec §FR-004]
- [ ] CHK016 - Is it stated that no-human checks cannot establish that metrics track listener judgements? [Assumption, Gap]

## Evidence and Regression

- [ ] CHK017 - Is a reproducibility check of the committed report required? [Regression, Spec §FR-007]
- [ ] CHK018 - Are the MG-273 calibration and MG-286 benchmark gates named as regressions to keep green? [Gap]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Items are for the lead reviewer.
