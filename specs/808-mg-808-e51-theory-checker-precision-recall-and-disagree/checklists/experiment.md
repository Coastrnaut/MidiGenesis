# Experiment and Recorded-Data Requirements Checklist: MG-808 (E51)

**Purpose**: Requirements-quality review against the preregistered entry E51 and the recorded-data rules
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text adequate; `/speckit-implement` reads but never changes markers.

## Fidelity to the registered entry

- [x] CHK001 - Is the primary metric (per-rule precision and recall with Wilson 95% and the 0.90 lower-bound rule) stated exactly as in E51? [Consistency, Spec §FR-002]
- [x] CHK002 - Are the verdict classes holds, fails and undetermined defined with their bound conditions? [Clarity, Spec §US1]
- [x] CHK003 - Are the two control checkers and the void rule stated? [Completeness, Spec §FR-003]
- [x] CHK004 - Are all E51 secondaries listed (F1, hard-negative false alarms, reference accuracy, kappa with cluster bootstrap 10,000 seed 20261203, disagreement categories, three-way agreement)? [Completeness, Spec §FR-004]
- [x] CHK005 - Is it stated that kappa is descriptive and never accuracy or a falsifier? [Clarity, Spec §US2]
- [x] CHK006 - Is the outcome mapping (support, null, contrary, not_estimable) defined for every case including a void control? [Completeness, Spec §FR-005]
- [x] CHK007 - Is "no p reported" consistent with the entry's weight check and family none? [Consistency, Spec §FR-005]

## Data and pinning

- [x] CHK008 - Is the labelled data named (R6-176 test split for the record, development split for tests) with the freeze-before-test rule? [Completeness, Spec §Edge Cases, Clarifications]
- [x] CHK009 - Is the disagreement set defined (songs, seeds, commands)? [Clarity, Clarifications Q5]
- [x] CHK010 - Is the definitions version of the primary (version 1) and the status of version 2 stated? [Clarity, Spec §Edge Cases]
- [x] CHK011 - Is the cadence input path (SMF, since notes input makes cad.type not applicable) specified? [Edge Case, Spec §Edge Cases]

## Process and safety

- [x] CHK012 - Is the product access restricted to the named studio commands? [Completeness, Spec §FR-001]
- [x] CHK013 - Are offline, 0 USD, no provider and no recorded LLM data stated? [Completeness, Clarifications Q4, Spec §SC-003]
- [x] CHK014 - Are exclusion rules (technical failures only, counted and listed) stated? [Completeness, Spec §Edge Cases]
- [x] CHK015 - Is the run of record named as open with its predecessors and divergence note? [Dependency, Spec §US3, §FR-007]
- [x] CHK016 - Is the holdout exclusion stated? [Assumption, Spec §Edge Cases]
- [x] CHK017 - Is the MG-721 fallback (existing stats.py API, local kappa, deviation if it differs) documented? [Assumption, Spec §Assumptions]
- [x] CHK018 - Is the named test with its anchored ctest line given? [Measurability, Spec §SC-004]
- [x] CHK019 - Are the evidence files of the run of record named (result.md and result.json under results/E-51; disagreements.json as a run output)? [Completeness, Spec §US3]

## Notes

- Evaluated 2026-12-06. Fixed before ticking: CHK001 (the entry's "10 rules" vs nine named families, recorded as a
  preregistration wording mismatch), CHK004 (three-way agreement added to FR-004), CHK014 (exclusion text made
  exact). 19/19 met.
