# Decompile Requirements Quality Checklist: MG-3764

**Purpose**: Review the decompile behaviour, reporting and compatibility requirements before tasks
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text satisfactory; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is the default handling defined for both overlap shapes (later start inside, same start)? [Completeness, Spec §Clarifications, FR-001]
- [x] CHK002 Is the opt-in result defined as exactly the MG-665 output? [Completeness, Spec §FR-003]
- [x] CHK003 Are the report kinds, severities and message wording specified? [Completeness, Spec §Clarifications, contracts/cli.md]
- [x] CHK004 Is the usage text change named? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 Is "same-pitch overlap" defined (one track, one pitch, later start before earlier end)? [Clarity, Spec §Key Entities]
- [x] CHK006 Is the note order used to pick the left-out note of a same-start pair stated? [Clarity, Spec §Clarifications, data-model.md]
- [x] CHK007 Is it stated which entry points change and which keep the split? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK008 Do the spec, data model and contract use the same report kind names? [Consistency]
- [x] CHK009 Is the trim rule consistent with what the MIDI export already does to such notes? [Consistency, Spec §Background, research.md]

## Acceptance Criteria Quality

- [x] CHK010 Are AC-1 and AC-2 measurable as track and count values (SC-001, SC-002)? [Measurability, Spec §SC-001..002]
- [x] CHK011 Is "no change for songs without overlaps" measurable as byte identity? [Measurability, Spec §SC-003, FR-004]

## Scenario and Edge Case Coverage

- [x] CHK012 Is a long note containing a shorter same-pitch note covered? [Edge Case, Spec §Edge Cases]
- [x] CHK013 Is the stored-plan path of a project (MG-1398) addressed? [Coverage, Spec §Clarifications]
- [x] CHK014 Are controllers, bends, sections and harmony stated as unchanged? [Coverage, Spec §Edge Cases]

## Dependencies and Assumptions

- [x] CHK015 Are the test inputs planted or generated (no delivered song, no dataset)? [Assumption, Spec §Assumptions]
- [x] CHK016 Is the Qt-free core constraint stated for the library change? [Dependency, plan.md §Technical Context]

## Notes

- Reviewed after generation; items ticked only when met.
