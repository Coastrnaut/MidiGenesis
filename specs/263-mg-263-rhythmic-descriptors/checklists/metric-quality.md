# Metric Quality Checklist: MG-263 Rhythmic descriptors

**Purpose**: Unit tests for the requirements text of the rhythm.ext family.
**Created**: 2026-11-30
**Defaults (autonomous run)**: depth Standard; audience PR reviewer; focus known rhythm fixtures across meters and swing.

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; not implementation status.

## Requirement Completeness

- [x] CHK001 Are all six descriptors specified with formula, units, normalization, unknown rule and confidence? [Completeness, Spec §FR-001, §FR-005, Data model]
- [x] CHK002 Is the metrical hierarchy specified for simple, compound and irregular meters? [Completeness, Spec §FR-003, §Clarifications]
- [x] CHK003 Are the swing declaration, its valid range and invalid-value behaviour specified? [Completeness, Spec §FR-004, §US3]

## Requirement Clarity

- [x] CHK004 Is the syncopation rule (which positions are compared, how long rests count) unambiguous? [Clarity, Spec §Clarifications, §Edge Cases]
- [x] CHK005 Are quantization resolution and rounding (including rounding into the next bar) defined? [Clarity, Spec §Edge Cases, Data model]
- [x] CHK006 Is the median of an even number of intervals defined? [Clarity, Data model]

## Requirement Consistency

- [x] CHK007 Are units consistent (sixteenths for the histogram, quarter notes for the median)? [Consistency, Spec §Clarifications, Data model]
- [x] CHK008 Do unknown conditions in US4 match the data-model table? [Consistency, Spec §US4, Data model]

## Acceptance Criteria Quality

- [x] CHK009 Are worked values given for 4/4, 3/4 and 6/8 fixtures with tolerances? [Measurability, Spec §US1, §SC-001]
- [x] CHK010 Is swing equivalence stated as exact equality on all six descriptors? [Measurability, Spec §SC-002]
- [x] CHK011 Is tempo invariance a stated, testable outcome? [Measurability, Spec §US2, §SC-003]

## Scenario & Edge Case Coverage

- [x] CHK012 Are disagreement fixtures required against each related baseline rhythm metric? [Coverage, Spec §FR-006]
- [x] CHK013 Are meter changes, zero-duration notes, drums and the 256-bar bound addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 Are the undeclared-swing outcomes (literal reading) specified? [Coverage, Spec §US3]

## Non-Functional, Dependencies & Assumptions

- [x] CHK015 Is baseline byte-identity a testable requirement and the dump extension additive? [Traceability, Spec §FR-008, Contract]
- [x] CHK016 Is it stated that syncopation is not to be maximized (inverted-U evidence) and no groove claim is made? [Assumption, Spec §Assumptions, Research]
- [x] CHK017 Are sources (S019, S022, S023, S020) cited with the note that S019 is known via secondary summaries? [Provenance, Plan §Constitution Check]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Autonomous review 2026-11-30 (performed by the implementing agent itself, not an independent human reviewer; owner instruction "work autonomously with documented defaults"): all 17 items judged satisfied against spec.md (incl. Clarifications), data-model.md, research.md and the contract. Analyze finding C1 (accent fixture velocities) resolved by using velocity 90 for every note. An independent review remains open for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent, not a human): items re-read against spec.md, research.md and docs/metrics/round2-families.md with spot checks of proxy wording, tolerances and unknown-value rules; all checked items confirmed.
