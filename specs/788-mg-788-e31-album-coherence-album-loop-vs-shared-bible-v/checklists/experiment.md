# Experiment and Recorded-Data Requirements Checklist: E31 album coherence (MG-788)

**Purpose**: Requirement-quality review of the E31 experiment feature (domain sets experiment + recorded) before merge
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it never means implementation is done.

## Requirement Completeness

- [x] CHK001 Is the registered primary metric stated exactly as in entry E31 (held-out link rate minus chance, A minus B)? [Completeness, Spec §FR-003, Plan §Registered analysis]
- [x] CHK002 Are all four arms (A, B, C, D) defined with what each holds constant? [Completeness, Spec §FR-002]
- [x] CHK003 Are every secondary of the entry listed, including B vs C ownership and the diversity non-inferiority margin? [Completeness, Spec §FR-005]
- [x] CHK004 Is the unit of analysis (album brief, seed mean) and n = 24 stated? [Completeness, Spec §FR-002]
- [x] CHK005 Are the outputs (result fields and run-folder files) named? [Completeness, Spec §FR-008, contracts/e31-result.md]
- [x] CHK006 Is the evidence-log location for the feature's own test runs named? [Completeness, Spec §FR-011]

## Requirement Clarity

- [x] CHK007 Is the construction of the 24 album briefs from R6-004 songs defined unambiguously (which songs, which order)? [Clarity, Spec §FR-002, Clarifications]
- [x] CHK008 Are the related-by-construction pairs named and their treatment (primary without, sensitivity with) defined? [Clarity, Spec §FR-006]
- [x] CHK009 Is "held out" defined, together with the stated limitation that the detector is not independent? [Clarity, Spec §FR-007]
- [x] CHK010 Is the outcome mapping (support, null, contrary, not_estimable, not_run) defined with its decision rule? [Clarity, Spec §FR-004, contracts]
- [x] CHK011 Is the diversity representation defined as disjoint from the primary's fingerprints? [Clarity, Spec §FR-005, Plan §Design 6]

## Requirement Consistency

- [x] CHK012 Does the plan's registered analysis copy the entry's methods, fallback, support predicate and falsifier without change? [Consistency, Plan §Registered analysis]
- [x] CHK013 Is the 12 vs 24 album-brief discrepancy between the R6-104 prompt and the entry resolved in one place? [Consistency, Clarifications, Plan §Assumptions]
- [x] CHK014 Are the raw-p-only and no-adjusted-value rules consistent between the plan and the result contract? [Consistency, Plan §Registered analysis, contracts]

## Acceptance Criteria Quality

- [x] CHK015 Are acceptance scenarios given in Given/When/Then for each user story? [Measurability, Spec §User Scenarios]
- [x] CHK016 Is every success criterion objectively checkable (planted outcomes, exclusion of related albums, 0 outbound, 1 test)? [Measurability, Spec §SC-001..004]

## Scenario and Edge Case Coverage

- [x] CHK017 Are missing-command, crash/timeout exclusion and unmeasured-pair cases addressed? [Coverage, Spec §Edge Cases]
- [x] CHK018 Is the behaviour defined when the product lacks the cross-track link measurement (blocker) instead of imputing the primary? [Edge Case, Plan §Summary, Known issues]

## Non-Functional, Recorded Data and Dependencies

- [x] CHK019 Are the offline, zero-outbound, 0 USD, no-silent-fallback and mock-is-not-a-model rules stated? [Non-Functional, Spec §FR-012]
- [x] CHK020 Is the provenance labelling of any recorded LLM data (model and date) required? [Recorded, Spec §FR-012]
- [x] CHK021 Are the predecessors (MG-768, MG-769 evidence build) and the run-of-record dependency documented with a divergence note? [Dependency, Spec §FR-010, Plan §Divergence note]
- [x] CHK022 Are pinning requirements (seeds family, evidence build, fixture manifest hash, entry hash) stated? [Dependency, Plan §Registered analysis]
- [x] CHK023 Is the song-keeping rule (every realised song kept, only paths and hashes committed) required? [Recorded, Spec §FR-008]

## Notes

- S4.1 review 2026-12-06: CHK022 fixed in plan.md (entry hash and evidence-build fields added to the pinning line);
  every other item met as written. 23/23 ticked.
