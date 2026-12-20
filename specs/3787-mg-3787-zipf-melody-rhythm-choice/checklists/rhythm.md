# Rhythm Choice Requirements Quality Checklist: Zipf melody rhythm choice

**Purpose**: Validate the rhythm-choice requirements before implementation
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are all three rhythm values defined with their note values? [Completeness, Spec §FR-002..FR-004]
- [ ] CHK002 - Are range, default, whole-number and opt-in properties of the parameter all stated? [Completeness, Spec §FR-001]
- [ ] CHK003 - Are the catalogue places that must list the parameter named? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK004 - Is "onset-interval histogram" defined precisely enough to compute? [Clarity, Spec §Clarifications, §Key Entities]
- [ ] CHK005 - Is the reference length of the note values (beat of the start bar vs fixed ticks) stated for each value? [Clarity, Spec §FR-003, §FR-004]
- [ ] CHK006 - Is the surface that refuses a fractional or out-of-range value named? [Clarity, Spec §US1 scenario 6]

## Requirement Consistency

- [ ] CHK007 - Are the default-identity promise (FR-002) and the fingerprint promise (FR-007, SC-002) consistent? [Consistency]
- [ ] CHK008 - Is the pitch-independence requirement (FR-005) consistent with drawing durations from the same seed? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [ ] CHK009 - Is "different histograms" measurable for each of the three pairs? [Measurability, Spec §SC-001]
- [ ] CHK010 - Is the failure to be caught (choice ignored) tied to a requirement? [Acceptance Criteria, Spec §FR-008]
- [ ] CHK011 - Is the CTest name exactly the ledger's? [Traceability, Spec §FR-008]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Is the cut last note at the end of the span addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 - Are seed policy, engine version and sampler behaviour addressed? [Coverage, Spec §Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK014 - Are the Qt-free core and no-CHART-change constraints stated? [Non-Functional, Spec §FR-009]
- [ ] CHK015 - Are the predecessor and the reused opt-in pattern documented? [Dependency, Spec §Dependencies]

## Notes

- `/speckit-implement` reads the checklist state; it does not change the markers.
