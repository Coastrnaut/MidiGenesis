# Metric Quality Checklist: MG-262 Tonal tension descriptors

**Purpose**: Unit tests for the requirements text of the tension family.
**Created**: 2026-11-30
**Defaults (autonomous run)**: depth Standard; audience PR reviewer; focus known examples, no perception guarantee, source attribution and legal status.

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; not implementation status.

## Requirement Completeness

- [x] CHK001 Are all five descriptors specified with formula, units, normalization, unknown rule and confidence? [Completeness, Spec §FR-001, §FR-004, Data model]
- [x] CHK002 Is the per-bar curve's content (fields) specified as a reusable result? [Completeness, Spec §FR-002, Contract]
- [x] CHK003 Is the legal/provenance review recorded per source? [Completeness, Spec §FR-006, Research]

## Requirement Clarity

- [x] CHK004 Are window, key reference, proxy weights and resolution threshold defined without ambiguity? [Clarity, Spec §Clarifications]
- [x] CHK005 Is the minor-type scale list for the tonic triad explicit? [Clarity, Spec §Clarifications, Data model]
- [x] CHK006 Is "proxy" wording required wherever the tension value appears, with no perception or emotion claim? [Clarity, Spec §FR-003, §US3]

## Requirement Consistency

- [x] CHK007 Are normalizations consistent between spec assumptions and data model? [Consistency, Spec §Assumptions, Data model]
- [x] CHK008 Do unknown conditions in US4 match the data-model table? [Consistency, Spec §US4, Data model]

## Acceptance Criteria Quality

- [x] CHK009 Are known examples given with numeric values and tolerances (distances, dispersion, lag)? [Measurability, Spec §US1, §US2, §SC-001]
- [x] CHK010 Is the cadence rise/fall criterion quantified across all 12 keys? [Measurability, Spec §SC-002]
- [x] CHK011 Is a disagreement fixture against pitch-class entropy specified? [Measurability, Spec §FR-005, §US1]

## Scenario & Edge Case Coverage

- [x] CHK012 Are meter changes, key changes, empty bars and notes spanning bars addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK013 Are flat curves, censored resolutions and too few sections addressed? [Edge Case, Spec §Edge Cases, §US4]
- [x] CHK014 Is the behaviour for custom/unknown scale names defined? [Edge Case, Spec §Edge Cases]

## Non-Functional, Dependencies & Assumptions

- [x] CHK015 Is baseline byte-identity a testable requirement and is the dump extension additive? [Traceability, Spec §FR-008, Contract]
- [x] CHK016 Is the known limitation of the proxy (bare fifth below triad) and non-comparability with published values documented? [Assumption, Spec §Clarifications, §Assumptions]
- [x] CHK017 Is opposing evidence (tension is not purely harmonic, S009) cited? [Provenance, Research]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Autonomous review 2026-11-30 (performed by the implementing agent itself, not an independent human reviewer; owner instruction "work autonomously with documented defaults"): all 17 items judged satisfied against spec.md (incl. Clarifications), research.md (legal/provenance table), data-model.md and the contract. Analyze finding U1 (bar-to-section membership = startBar <= bar < startBar + bars) is applied in the implementation and docs. An independent review remains open for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent, not a human): items re-read against spec.md, research.md and docs/metrics/round2-families.md with spot checks of proxy wording, tolerances and unknown-value rules; all checked items confirmed.
