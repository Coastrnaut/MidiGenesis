# Compare Metrics Requirements Quality Checklist: MG-502

**Purpose**: Reviewer audit of the MG-502 requirements (no universal quality score, measured values with uncertainty, unknowns, target ranges, localized findings, comparison provenance, read-only behaviour, accessibility, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the implementation is done. Generated items are left unchecked.

## Requirement Completeness

- [x] CHK001 - Are all value fields of a cell (raw, units, normalized, confidence, unknown, explanation) enumerated? [Completeness, Spec §FR-002]
- [x] CHK002 - Is the source of the advisory target range (style table vs registry neutral range) and its labelling required? [Completeness, Spec §FR-004, §Clarifications]
- [x] CHK003 - Are every provenance field and the fingerprint rule specified? [Completeness, Spec §FR-008]
- [x] CHK004 - Are the default metrics for localized findings and their per-candidate limit defined? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 - Is "no universal quality score" stated as a checkable property (no aggregate field, forbidden phrases)? [Clarity, Spec §FR-006, §SC-002]
- [x] CHK006 - Is the reference column and the sign of a difference defined? [Clarity, Spec §Clarifications, §FR-005]
- [x] CHK007 - Is "uncertainty" defined in terms of existing registry confidence rather than a new model? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is the style resolution order unambiguous? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK009 - Is the read-only/no-write requirement consistent with the panel and with the provenance reproducibility claim? [Consistency, Spec §FR-009, §SC-004]
- [x] CHK010 - Are unknown rules consistent between values, differences and findings? [Consistency, Spec §FR-003, §FR-005]

## Acceptance Criteria Quality

- [x] CHK011 - Is the oracle for "values equal the registry" independent of the code under test? [Measurability, Spec §SC-001]
- [x] CHK012 - Is fingerprint stability required across a reopen and sensitivity to a changed input? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are refusals (count, duplicate, unknown/damaged record, unregistered metric, base token mismatch) all specified with no partial result? [Coverage, Spec §Edge Cases, §Clarifications]
- [x] CHK014 - Are candidates of different tasks or bases addressed? [Coverage, Spec §Edge Cases]
- [x] CHK015 - Is an empty candidate version addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK016 - Is the absence of network/provider access and Qt in the core required? [Security, Spec §NFR-001, §FR-009]
- [x] CHK017 - Is a performance expectation stated without claiming unmeasured numbers? [Performance, Spec §NFR-002]
- [x] CHK018 - Are keyboard access and spoken names required for every panel control? [Accessibility, Spec §FR-010, §SC-005]

## Dependencies, Regression and Evidence

- [x] CHK019 - Are the reused registry, localization and candidate store named as unchanged with their tests as regression proof? [Regression, Spec §Assumptions]
- [x] CHK020 - Is lock/revision invariance covered (comparing changes no version, head or lock)? [Coverage, Spec §FR-009, §SC-005]

## Notes

- Agent review pass 2026-12-01: no gaps requiring spec changes found; lock/revision invariance is covered by the no-write requirement. Items left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; measured metrics with uncertainty, no aggregate score; mock providers only; panels undocked pending MG-511 journey
