# Metric Quality Checklist: MG-259 Interval descriptors

**Purpose**: Unit tests for the requirements text of the interval family.
**Created**: 2026-11-30
**Defaults (autonomous run)**: depth Standard; audience PR reviewer; focus toy-melody exactness + non-redundancy.

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; not implementation status.

## Requirement Completeness

- [x] CHK001 Are all six descriptors specified with formula, units, normalization, unknown rule and confidence? [Completeness, Spec §FR-001..FR-003, Data model]
- [x] CHK002 Is the monophonic policy (track selection and per-onset reduction) written out in the requirements, not only in code? [Completeness, Spec §FR-005, US3]
- [x] CHK003 Is the bound on repeat search length documented with its effect on long melodies? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK004 Are "leap", "reversal", "fill" and "repeat" defined with numeric thresholds? [Clarity, Spec §Assumptions, §Clarifications]
- [x] CHK005 Is the treatment of repeated notes stated per metric? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK006 Are minimum-note requirements in the clarification consistent with the unknown conditions in the data model? [Consistency, Spec §Clarifications, Data model]
- [x] CHK007 Is the declared overlap class for reversal rate (high-overlap) consistent with the claim that it is distinct? [Consistency, Research, Spec §FR-004]

## Acceptance Criteria Quality

- [x] CHK008 Are toy-melody expected values given exactly with hand arithmetic and tolerance? [Measurability, Spec §US1, §SC-001]
- [x] CHK009 Are the non-redundancy fixtures specified with the expected disagreement direction for each baseline pair? [Measurability, Spec §US2, §SC-002]

## Scenario & Edge Case Coverage

- [x] CHK010 Are empty, drums-only, one-note and two-note outcomes each defined? [Coverage, Spec §US3]
- [x] CHK011 Is the case "leap as final interval" defined? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Is the no-Lead-track selection rule defined, including ties? [Edge Case, Gap]

## Non-Functional, Dependencies & Assumptions

- [x] CHK013 Is a runtime bound stated for the reference song? [Non-Functional, Plan §Performance]
- [x] CHK014 Are literature sources for gap-fill recorded as concepts only (no copied code)? [Assumption, Research]
- [x] CHK015 Is baseline preservation stated as a testable requirement? [Traceability, Spec §FR-007, §SC-004]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead reviewer pass 2026-11-30 (autonomous, owner instruction "use best judgement"): items reviewed against spec.md, docs/metrics/round2-families.md (non-redundancy rationale per metric), docs/metrics/baseline-audit.md, the frozen fixture tests/fixtures/metrics/baseline_v1.txt and its guards, and the independent oracle (oracle.metric_families, 126/126 values agree). Target ranges remain advisory until MG-273 calibration.
