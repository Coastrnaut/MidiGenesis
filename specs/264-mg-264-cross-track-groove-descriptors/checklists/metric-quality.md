# Metric Quality Checklist: MG-264 Cross-track groove descriptors

**Purpose**: Unit tests for the requirements text of the groove family.
**Created**: 2026-11-30
**Defaults (autonomous run)**: depth Standard; audience PR reviewer; focus synthetic multitrack tests and genre-conditioned targets.

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; not implementation status.

## Requirement Completeness

- [x] CHK001 Are all five descriptors specified with formula, units, normalization, unknown rule and confidence? [Completeness, Spec §FR-001, §FR-002, Data model]
- [x] CHK002 Are genre targets specified for every groove metric and every named genre? [Completeness, Spec §FR-003, §US3]
- [x] CHK003 Are "part", "kick", "bass" and "drum track" defined? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK004 Is the near-coincidence tolerance quantified and is its inclusivity stated? [Clarity, Spec §Edge Cases]
- [x] CHK005 Is the pairing rule for timing deviation (direction, nearest, ties) unambiguous? [Clarity, Spec §Clarifications]
- [x] CHK006 Is the coverage universe (which bars, which grid) defined? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK007 Is it consistent that alignment is tempo invariant while timing deviation is in physical time? [Consistency, Spec §US1, §Edge Cases]
- [x] CHK008 Do unknown conditions in US4 match the data-model table? [Consistency, Spec §US4, Data model]

## Acceptance Criteria Quality

- [x] CHK009 Are synthetic multitrack values given with worked arithmetic and tolerances? [Measurability, Spec §US1, §US2, §SC-001]
- [x] CHK010 Is genre conditioning measurable (same value, different interpretation)? [Measurability, Spec §SC-002, §US3]

## Scenario & Edge Case Coverage

- [x] CHK011 Are single-part, no-kick and no-bass inputs assigned outcomes? [Coverage, Spec §US4]
- [x] CHK012 Is the case where one part fills every grid slot addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK013 Are non-GM drum kits declared out of scope? [Edge Case, Research]

## Non-Functional, Dependencies & Assumptions

- [x] CHK014 Is baseline byte-identity a testable requirement and the dump extension additive? [Traceability, Spec §FR-006, Contract]
- [x] CHK015 Are genre ranges labelled uncalibrated conventions with no groove/pleasure claim? [Assumption, Spec §Assumptions]
- [x] CHK016 Are sources (S020, S024, S025) cited for the shared-pulse framing? [Provenance, Plan §Constitution Check, Research]
- [x] CHK017 Is the dependency on the MG-263 grid and MG-261 style table documented? [Dependency, Plan §Summary]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Autonomous review 2026-11-30 (performed by the implementing agent itself, not an independent human reviewer; owner instruction "work autonomously with documented defaults"): all 17 items judged satisfied against spec.md (incl. Clarifications), data-model.md, research.md and the contract. Analyze finding A1 (witness value for SC-002) is handled in the test by searching a normalized value inside one genre range and outside another. Genre ranges remain uncalibrated conventions. An independent review remains open for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent, not a human): items re-read against spec.md, research.md and docs/metrics/round2-families.md with spot checks of proxy wording, tolerances and unknown-value rules; all checked items confirmed.
