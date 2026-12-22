# Performance Checklist: pan budget on a dense chord passage (MG-2562)

**Purpose**: Validate the performance requirements before implementation
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean implementation is done.

## Requirement Clarity

- [ ] CHK001 - Is the budget stated as a number with its statistic (p95, 100 ms) and its source (MG-545)? [Clarity, Spec §FR-004]
- [ ] CHK002 - Is the percentile method defined so two readers compute the same p95? [Clarity, Gap]
- [ ] CHK003 - Are the start and end of a timed sample defined, and what is excluded (OS queueing, presentation)? [Clarity, Spec §FR-002, §Assumptions]
- [ ] CHK004 - Is "dense chord" defined with counts (tracks, bars, chord size, pitch range)? [Clarity, Spec §FR-001]

## Requirement Completeness

- [ ] CHK005 - Are both pan directions given sample counts? [Completeness, Spec §US1]
- [ ] CHK006 - Is the view size, zoom and row height stated so results compare with MG-545? [Completeness, Spec §Clarifications]
- [ ] CHK007 - Is every report field listed, including where the report is written? [Completeness, Spec §FR-005]

## Honesty and Effect Checks

- [ ] CHK008 - Is it required that every sample moves the view and draws a frame, so a fast no-op cannot pass? [Measurability, Spec §FR-003]
- [ ] CHK009 - Is it stated that no step is simulated and no time estimated? [Honesty, Spec §FR-002]

## Robustness

- [ ] CHK010 - Are measures against timing noise stated (warm-up, running alone, the gate's single rerun)? [Reliability, Spec §FR-004]
- [ ] CHK011 - Is the behaviour at the song's end or top row stated? [Edge Case, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK012 - Is the test name tied to the requirements and to both named planted faults? [Measurability, Spec §FR-006]
- [ ] CHK013 - Is the offline, no-provider constraint stated? [Offline, Spec §FR-007]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
