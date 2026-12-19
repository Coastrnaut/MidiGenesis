# Arrangement Requirements Quality Checklist: ENERGY drives the arrangement

**Purpose**: Unit tests for the requirements of MG-3756 (grammar compatibility, safety, determinism, evidence)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirements-quality item satisfied, not that code is done.

## Requirement Completeness

- [ ] CHK001 - Is the opt-in switch and its JSON and canonical text form specified? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are all three energy responses (rest, thin, double) specified with numeric thresholds? [Completeness, Spec §FR-003..FR-005]
- [ ] CHK003 - Is the order of the energy steps relative to DENSITY, TENSION and the velocity factor defined? [Clarity, Spec §Clarifications]

## Requirement Clarity

- [ ] CHK004 - Is 'support role' defined by an explicit role list? [Clarity, Spec §FR-004]
- [ ] CHK005 - Is 'strong beat' defined for 4/4 and for other metres? [Clarity, Spec §FR-005]
- [ ] CHK006 - Is the `contrast_below_intent` rule stated with exact thresholds and measures? [Clarity, Spec §FR-007]

## Compatibility and Determinism

- [ ] CHK007 - Is byte-identity for plans without the switch stated as a requirement and a success criterion? [Consistency, Spec §FR-002, §SC-003]
- [ ] CHK008 - Is it stated that `energy_entry` never reaches an engine? [Completeness, Spec §FR-004]
- [ ] CHK009 - Is the readout's seed default specified so that it is reproducible? [Clarity, Spec §FR-008]

## Scenario and Edge Coverage

- [ ] CHK010 - Are THEME cells, PATCH notes, locked notes and sections without ENERGY addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK011 - Is the single-section plan (no pair) case addressed? [Edge Case, Spec §Clarifications]

## No CHART Targets and Evidence

- [ ] CHK012 - Is it a requirement that no CHART term, metric or gate reads the readout, with a guard? [Completeness, Spec §FR-009]
- [ ] CHK013 - Are the tests that carry the evidence named? [Traceability, Plan §Evidence]

## Notes

- `/speckit-implement` reads these markers but does not change them.
