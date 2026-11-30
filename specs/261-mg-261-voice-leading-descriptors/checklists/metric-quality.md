# Metric Quality Checklist: MG-261 Voice-leading descriptors

**Purpose**: Unit tests for the requirements text of the voice family.
**Created**: 2026-11-30
**Defaults (autonomous run)**: depth Standard; audience PR reviewer; focus brute-force voicing oracle + style-aware interpretation.

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; not implementation status.

## Requirement Completeness

- [x] CHK001 Are all six descriptors specified with formula, units, normalization, unknown rule and confidence? [Completeness, Spec §FR-001, §FR-003, Data model]
- [x] CHK002 Is the assignment rule for pitch-class sets of unequal size fully specified? [Completeness, Spec §Clarifications]
- [x] CHK003 Are the styles, the metrics they cover and their advisory ranges enumerated? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK004 Is "sonority" defined precisely (which notes, at which ticks, sustained notes)? [Clarity, Spec §Key Entities, §Clarifications]
- [x] CHK005 Are "tendency tone" and "resolution" defined by explicit pitch-class rules for major and minor keys? [Clarity, Spec §Assumptions]
- [x] CHK006 Is "parallel perfect interval" defined including compound intervals and the motion requirement? [Clarity, Spec §Edge Cases]
- [x] CHK007 Is the part order for crossing defined, including ties? [Clarity, Spec §Clarifications, §Edge Cases]

## Requirement Consistency

- [x] CHK008 Is it consistent that styles change interpretation but never values, across FR-005 and US3? [Consistency, Spec §FR-005, §US3]
- [x] CHK009 Do the unknown conditions in US4 match the data-model table? [Consistency, Spec §US4, Data model]

## Acceptance Criteria Quality

- [x] CHK010 Are fixture values stated with hand arithmetic and a numeric tolerance? [Measurability, Spec §SC-001]
- [x] CHK011 Is the brute-force comparison sized (number of set pairs, set sizes)? [Measurability, Spec §SC-002]
- [x] CHK012 Is a disagreement fixture against the baseline smoothness metric required? [Measurability, Spec §FR-004, §US1]

## Scenario & Edge Case Coverage

- [x] CHK013 Are empty, drums-only, monophonic and single-track inputs each assigned an outcome? [Coverage, Spec §US4]
- [x] CHK014 Are identical consecutive sonorities, doubled pitch classes and final notes addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK015 Is the behaviour for an unregistered style and for unknown values defined? [Coverage, Spec §US3]

## Non-Functional, Dependencies & Assumptions

- [x] CHK016 Is baseline byte-identity a testable requirement and are offline/no-Qt constraints stated? [Traceability, Spec §FR-008, Plan §Constraints]
- [x] CHK017 Are sources (S014, S002) cited and is independent implementation (no GPL code) required? [Provenance, Research]
- [x] CHK018 Is the statement that values are not quality judgements and that targets are uncalibrated present? [Assumption, Spec §Edge Cases, §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Autonomous review 2026-11-30 (performed by the implementing agent itself, not an independent human reviewer; owner instruction "work autonomously with documented defaults"): all 18 items judged satisfied against spec.md (incl. Clarifications), data-model.md, research.md and plan.md. Analyze finding U1 (dominant-seventh rule without a chord map: only the leading-tone rule applies) is recorded in docs/metrics/round2-families.md. An independent review remains open for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent, not a human): items re-read against spec.md, research.md and docs/metrics/round2-families.md with spot checks of proxy wording, tolerances and unknown-value rules; all checked items confirmed.
