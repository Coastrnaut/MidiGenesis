# Import Requirements Quality Checklist: MG-1606

**Purpose**: Unit tests for the requirements of the format 0 split and the instrument-change warning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [ ] CHK001 - Are the parts a format 0 file gives specified by count, channel, role and name? [Completeness, Spec §US1]
- [ ] CHK002 - Is every field of the new warning named (track, channel, tick, old and new instrument)? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is every surface that shows the warning named, with which feature or split delivers each? [Completeness, Spec §FR-004]
- [ ] CHK004 - Is the behaviour for parts without notes defined? [Gap, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK005 - Is "mid-song" defined by a measurable rule (later tick than the first note start)? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is "different instrument" defined, including a change back to the same one? [Clarity, Spec §Edge Cases]
- [ ] CHK007 - Is the numbering (0- or 1-based) of track, channel and instrument stated? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK008 - Are the format 1 scenarios consistent with the clarification that the warning applies to any format? [Consistency, Spec §US2]
- [ ] CHK009 - Is FR-005 (song unchanged) consistent with flag-only handling in the Assumptions? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [ ] CHK010 - Are SC-001..SC-004 countable? [Measurability, Spec §SC]
- [ ] CHK011 - Does the acceptance fail text ("all channels kept in one track with no loss flag") map to a scenario that would catch it? [Traceability, Spec §US1]

## Scenario and Edge Coverage

- [ ] CHK012 - Are several changes on one channel and the drum channel covered? [Coverage, Spec §Edge Cases]

## Non-Functional and Dependencies

- [ ] CHK013 - Is it stated that stored projects replay unchanged and the old route stays (no stored field added)? [Assumption, Spec §FR-005]
- [ ] CHK014 - Is the offline, no-provider nature of the test stated? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
