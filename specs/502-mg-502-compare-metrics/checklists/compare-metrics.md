# Compare Metrics Requirements Quality Checklist: MG-502

**Purpose**: Reviewer audit of the MG-502 requirements (no universal quality score, measured values with uncertainty, unknowns, target ranges, localized findings, comparison provenance, read-only behaviour, accessibility, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the implementation is done. Generated items are left unchecked.

## Requirement Completeness

- [ ] CHK001 - Are all value fields of a cell (raw, units, normalized, confidence, unknown, explanation) enumerated? [Completeness, Spec §FR-002]
- [ ] CHK002 - Is the source of the advisory target range (style table vs registry neutral range) and its labelling required? [Completeness, Spec §FR-004, §Clarifications]
- [ ] CHK003 - Are every provenance field and the fingerprint rule specified? [Completeness, Spec §FR-008]
- [ ] CHK004 - Are the default metrics for localized findings and their per-candidate limit defined? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK005 - Is "no universal quality score" stated as a checkable property (no aggregate field, forbidden phrases)? [Clarity, Spec §FR-006, §SC-002]
- [ ] CHK006 - Is the reference column and the sign of a difference defined? [Clarity, Spec §Clarifications, §FR-005]
- [ ] CHK007 - Is "uncertainty" defined in terms of existing registry confidence rather than a new model? [Clarity, Spec §Clarifications]
- [ ] CHK008 - Is the style resolution order unambiguous? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK009 - Is the read-only/no-write requirement consistent with the panel and with the provenance reproducibility claim? [Consistency, Spec §FR-009, §SC-004]
- [ ] CHK010 - Are unknown rules consistent between values, differences and findings? [Consistency, Spec §FR-003, §FR-005]

## Acceptance Criteria Quality

- [ ] CHK011 - Is the oracle for "values equal the registry" independent of the code under test? [Measurability, Spec §SC-001]
- [ ] CHK012 - Is fingerprint stability required across a reopen and sensitivity to a changed input? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are refusals (count, duplicate, unknown/damaged record, unregistered metric, base token mismatch) all specified with no partial result? [Coverage, Spec §Edge Cases, §Clarifications]
- [ ] CHK014 - Are candidates of different tasks or bases addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK015 - Is an empty candidate version addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK016 - Is the absence of network/provider access and Qt in the core required? [Security, Spec §NFR-001, §FR-009]
- [ ] CHK017 - Is a performance expectation stated without claiming unmeasured numbers? [Performance, Spec §NFR-002]
- [ ] CHK018 - Are keyboard access and spoken names required for every panel control? [Accessibility, Spec §FR-010, §SC-005]

## Dependencies, Regression and Evidence

- [ ] CHK019 - Are the reused registry, localization and candidate store named as unchanged with their tests as regression proof? [Regression, Spec §Assumptions]
- [ ] CHK020 - Is lock/revision invariance covered (comparing changes no version, head or lock)? [Coverage, Spec §FR-009, §SC-005]

## Notes

- Agent review pass 2026-12-01: no gaps requiring spec changes found; lock/revision invariance is covered by the no-write requirement. Items left unchecked for the lead.
