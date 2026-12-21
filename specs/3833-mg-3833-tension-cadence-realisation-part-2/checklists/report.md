# Report and Sound Rules Checklist: What the directions of a plan really change

**Purpose**: Test the quality of the requirements on the report and on sound rules 3
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written; it says nothing about the implementation.

## Requirement Completeness

- [x] CHK001 Is the list of directions closed, and is it stated which statements are not directions? [Completeness, Spec §Input, §Assumptions]
- [x] CHK002 Is it stated for each kind what it is meant to change? [Gap, Spec §FR-004]
- [x] CHK003 Is it stated which rules a stored song is repeated with? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK004 Is "no effect" defined by a comparison that anyone can repeat? [Clarity, Spec §FR-002]
- [x] CHK005 Is "the chord of the plan" defined for a heard chord with one note more or less? [Clarity, Spec §FR-006]
- [x] CHK006 Is "loudness stays" defined by a number and by what it is measured on? [Clarity, Spec §SC-004]

## Requirement Consistency

- [x] CHK007 Do the requirements agree that compiling keeps its messages while the report adds warnings? [Consistency, Spec §FR-003, §FR-009]
- [x] CHK008 Does the default of the sound rules agree with the rule that recorded songs stay? [Consistency, Spec §FR-007, §SC-005]

## Edge Case Coverage

- [x] CHK009 Is it stated what the ramp ends mean when a later direction (VELOCITY, bar levels, ENDING) also changes the loudness? [Gap, Spec §FR-005]
- [x] CHK010 Are plans that do not compile, neutral values, empty sections and unknown chords covered? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK011 Is it stated that the report writes nothing and sends nothing? [Completeness, Spec §FR-009]

## Review

2026-12-21: all items met. CHK002, CHK006 and CHK009 were not met at first; the spec got the table under FR-004, a measure for SC-004 and an edge case.
