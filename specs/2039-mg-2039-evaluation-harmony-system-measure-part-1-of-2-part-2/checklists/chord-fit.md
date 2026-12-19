# Chord Fit Requirements Checklist: Duration-aware chord fit (MG-2039)

**Purpose**: Unit tests for the requirements of the span chord fit
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality met; it is not implementation progress.

## Requirement Completeness

- [x] CHK001 Is the span share defined as a formula with numerator and denominator in time units? [Completeness, Spec §FR-001]
- [x] CHK002 Is the treatment of time with no chord sounding specified, including how it is reported? [Completeness, Spec §FR-003]
- [x] CHK003 Is the value for a track with no covered time specified (null, not 0)? [Completeness, Spec §FR-004]
- [x] CHK004 Are the exact output fields and where they appear listed? [Completeness, Spec §FR-005, contracts/span-chord-fit.md]

## Requirement Clarity

- [x] CHK005 Is "the chord sounding at a moment" defined, including overlapping chord events? [Clarity, Spec §Edge Cases, research.md R1]
- [x] CHK006 Is "chord tone" defined, including planned tensions? [Clarity, Spec §FR-002]
- [x] CHK007 Are rounding and units of the new fields stated? [Clarity, Spec §FR-008]

## Requirement Consistency

- [x] CHK008 Is the span rule stated to agree with the onset rule whenever no note crosses a chord change? [Consistency, Spec §SC-002]
- [x] CHK009 Do the no-pass-line requirement and the outcome requirement agree (span never decides pass or fail)? [Consistency, Spec §FR-005, §FR-006]

## Acceptance Criteria Quality

- [x] CHK010 Does each planted case have an exact expected number? [Measurability, Spec §User Stories, §SC-001, §SC-003]
- [x] CHK011 Is the test that proves the acceptance named? [Traceability, Spec §SC-001]

## Boundaries

- [x] CHK012 Are the onset share, its 0.5 line, the E29 autonomy loop, the CHART and the registry declared unchanged? [Boundary, Spec §FR-007]
- [x] CHK013 Is the no-chord-map case specified for both new fields? [Edge Case, Spec §Clarifications]
- [x] CHK014 Are drum, empty and zero-length notes addressed? [Coverage, Spec §Edge Cases]
