# Timing Requirements Quality Checklist: MG-151 Time and duration

**Purpose**: Unit tests for the time/duration requirements (exactness, pickups, score roundtrip, refusals, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md), [contract](../contracts/timeline.md)

Ownership: `[x]` = reviewer judged the requirement quality satisfied. Depth: standard; audience: PR reviewer.

## Requirement Completeness

- [x] CHK001 - Are conversion rules defined for positions, durations, ticks-to-positions and the score time map? [Completeness, Spec §FR-002..FR-005]
- [x] CHK002 - Are defaults (PPQ, meter, start tempo) specified for plans that omit them? [Completeness, Spec Edge Cases]
- [x] CHK003 - Is every impossible-time class mapped to a diagnostic code and path? [Completeness, Contract]

## Requirement Clarity

- [x] CHK004 - Is beat numbering inside the pickup bar unambiguous? [Clarity, Clarifications Q1]
- [x] CHK005 - Is the beat unit (denominator note) stated, including compound meters? [Clarity, Spec Edge Cases, Research R-151-4]
- [x] CHK006 - Is the score representation of non-integral-beat pickups precisely defined? [Clarity, Clarifications Q2]

## Requirement Consistency

- [x] CHK007 - Are PPQ and meter ranges consistent with MG-150 and the score time map? [Consistency, Data model]
- [x] CHK008 - Is the "no rounding of ticks" rule consistent with tempo microsecond rounding? [Consistency, Spec Assumptions, Research R-151-2]

## Acceptance Criteria Quality

- [x] CHK009 - Are roundtrip criteria quantified (≥100k ticks, grid resolutions, 100% bar starts)? [Measurability, Spec §SC-001..SC-003]
- [x] CHK010 - Is "roundtrip against canonical score" broken into objectively checkable steps (bar starts, validate, JSON, MIDI)? [Measurability, Clarifications Q5]

## Scenario & Edge Case Coverage

- [x] CHK011 - Are pickups that are too long, unrepresentable or absent all covered? [Coverage, Spec US3]
- [x] CHK012 - Are overflow bounds (bar ≤ 1,000,000) specified? [Edge Case, Spec Edge Cases]
- [x] CHK013 - Are positions beyond the plan end specified, including plans without sections? [Edge Case, Spec §FR-007]

## Non-Functional: Determinism, Offline, Locks, Dependencies

- [x] CHK014 - Is integer/rational-only arithmetic required (no floating point in tick math)? [Determinism, Spec §FR-008]
- [x] CHK015 - Is it stated that no new dependency or I/O is introduced and lock invariants are unaffected (no score mutation)? [Dependency, Assumption]

## Evidence & Regression

- [x] CHK016 - Are red-phase evidence and Debug/Release/core regressions required? [Traceability, Spec §SC-005]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
