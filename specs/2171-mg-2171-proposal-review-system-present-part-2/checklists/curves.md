# Performance Curves Requirements Checklist: MG-2171

**Purpose**: Requirements-quality review of the performance curve proposals (ritardando, sustain pedal, expression swell)
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-writing criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 - Are all three curve kinds named with their musical content (tempo points, controller 64, controller 11)? [Completeness, Spec §FR-001..FR-004]
- [ ] CHK002 - Is the path from candidate to song (staged change, person's approval) stated? [Completeness, Spec §FR-007]
- [ ] CHK003 - Are request bounds (percentage, bar count, names) specified with their refusals? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK004 - Is the ritardando's shape quantified (points per beat, end value, rounding, restoration)? [Clarity, Spec §FR-002, Clarifications]
- [ ] CHK005 - Are the pedal down/up positions defined exactly (bar start; half a beat before the bar end)? [Clarity, Spec §FR-003]
- [ ] CHK006 - Are the swell's first and last values and its spacing defined? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK007 - Is "notes unchanged" stated the same way in FR-005, the scenarios and SC-001 (pitch, start, length, velocity, articulation)? [Consistency]
- [ ] CHK008 - Is the drum refusal limited to pedal and swell consistently (ritardando still allowed)? [Consistency, Spec §FR-006, US2 scenario 2]

## Acceptance Criteria Quality

- [ ] CHK009 - Are SC-001..SC-004 countable from a fixture (candidate count, point counts, event counts, values)? [Measurability, Spec §SC]

## Scenario and Edge Case Coverage

- [ ] CHK010 - Is the last-section case (no restoring point) covered? [Edge Case, Spec §US1 scenario 2]
- [ ] CHK011 - Are locked track and locked section refusals covered? [Coverage, Spec §FR-006]
- [ ] CHK012 - Is the outcome for an unrepresentable position or a dry run that changes a note defined (candidate dropped with reason)? [Exception Flow, Spec §Edge Cases]
- [ ] CHK013 - Is the meter-change case for per-beat spacing defined? [Edge Case, Clarifications]

## Non-Functional and Constraints

- [ ] CHK014 - Are determinism and the absence of provider calls stated? [Non-Functional, Spec §FR-008]
- [ ] CHK015 - Is it stated that the existing shapes do not change? [Regression, Spec §FR-009]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
