# Experiment + Recorded-data Requirements Quality Checklist: E26 (MG-825)

**Purpose**: Unit tests for the requirements of a registered reproducibility check over the full evidence pipeline.
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the criterion met in spec.md, plan.md or contracts/. Reviewed by the group agent on
2026-12-06 (autonomous run).

## Preregistration

- [x] CHK001 Is the frozen entry named with its sha256 and is running it unchanged required? [Completeness, Spec §FR-001]
- [x] CHK002 Are the three arms (A, B, A') defined exactly as in the entry, including the rerun-all rule? [Clarity, Spec §FR-002]
- [x] CHK003 Is the set of entries each arm runs defined (offline ones run, others compared as `not_run` records)? [Completeness, Clarifications Q1, Spec §FR-002]
- [x] CHK004 Is every difference between the frozen design and the available tooling recorded as a deviation before any run? [Consistency, Plan §Deviations D1-D3]
- [x] CHK005 Does the plan's registered-analysis table cover every E26 field (arms, control, volatile fields, census, classification, predicate, stopping, exclusions, weight)? [Traceability, Plan §Registered analysis]

## Outcome and falsifier

- [x] CHK006 Are the outcome classes stated, including which does not apply to a census? [Completeness, Spec §FR-007]
- [x] CHK007 Is the support predicate stated exactly (three equal content roots and a detected control)? [Clarity, Spec §FR-007, US1/AC1]
- [x] CHK008 Is the file identity rate defined with its numerator and denominator? [Measurability, Spec §FR-003]
- [x] CHK009 Is it required that every mismatch is listed and none is classified away? [Coverage, Spec §FR-004, §Edge Cases]
- [x] CHK010 Is the positive control's detection rule defined, including an impure detection (extra files)? [Clarity, Spec US2/AC1-AC2, §FR-006]
- [x] CHK011 Is the handling of volatile fields defined so they can never change the outcome? [Consistency, Spec §FR-005, Clarifications Q2]
- [x] CHK012 Are failed arms, invalid bundles and a control file in a release bundle defined as not_estimable with a reason? [Edge Case, Spec §FR-007, §Edge Cases]

## Data and recorded LLM evidence

- [x] CHK013 Is recorded LLM data used only as recorded, labelled with model and date, with a mock arm never counted as evidence? [Coverage, Spec §FR-009, Clarifications Q4]
- [x] CHK014 Is the offline, 0 USD, no-provider and zero-outbound rule stated? [Non-Functional, Spec §FR-009]
- [x] CHK015 Is it required that the clean-room arm leaves the main checkout unchanged? [Non-Functional, Spec §FR-009]

## Records and reproducibility

- [x] CHK016 Are the manifest fields and the census file named? [Completeness, Spec §FR-008, Contract e26-result.md]
- [x] CHK017 Is the run order (after MG-769 and every other entry) and the pre-build-on-planted-bundles rule stated? [Dependency, Spec §Run hold]
- [x] CHK018 Is the stopping rule (each arm once, failures reported with exit code, never repeated) stated? [Clarity, Spec US3/AC1, §FR-007]
- [x] CHK019 Is the acceptance test named with its expected count? [Measurability, Spec §SC-004]
- [x] CHK020 Is it stated that E26 reports no p-value, enters no family and moves no claim reason? [Consistency, Spec §FR-010]

## Notes

- Review fix: CHK008 was unmet (the identity rate had no denominator); FR-003 now defines it.
