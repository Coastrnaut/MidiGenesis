# Explanation Honesty Checklist: expectation explanation

**Purpose**: Requirements-quality review of the input list, the planted inputs, the edge cases and the read-only promise
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text to meet the item; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 - Are the model's inputs named exactly, with their value ranges? [Completeness, Spec §US1, data-model.md]
- [x] CHK002 - Is it required that the input list comes from the model's own definition, not a copy? [Completeness, Spec §FR-003]
- [x] CHK003 - Are the per-note fields of the explanation listed? [Completeness, Spec §FR-002]
- [x] CHK004 - Is the choice of melody track defined, including the override and its refusal? [Completeness, Spec §FR-001, §Clarifications]

## Requirement Clarity

- [x] CHK005 - Is "planted extra input" defined both as a feature of the song and as an extra request parameter? [Clarity, Spec §US1 scenarios 2-3, §FR-005]
- [x] CHK006 - Is the melody of a polyphonic track defined? [Clarity, Edge Cases, Assumptions]
- [x] CHK007 - Is an absent input represented in a stated way? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 - Is FR-004 (start times) consistent with FR-002 (positions reported)? [Consistency, Spec §FR-002, §FR-004]
- [x] CHK009 - Do the planted kinds in US1, FR-004 and SC-002 name the same five changes? [Consistency]

## Acceptance Criteria Quality

- [x] CHK010 - Are the invariance and sensitivity outcomes countable? [Measurability, Spec §SC-001..SC-003]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are the one-note melody, the second note and a song without pitched tracks covered? [Edge Case, Edge Cases]
- [x] CHK012 - Is the refusal of an extra request parameter given an exit code and a moment (before reading)? [Exception Flow, Spec §FR-005]

## Non-Functional, Dependencies and Assumptions

- [x] CHK013 - Is the read-only, offline promise stated? [Non-Functional, Spec §FR-006]
- [x] CHK014 - Is it stated that the model itself is unchanged and that the score is an estimate, not a perception? [Assumption, Spec §Assumptions]

## Notes

- CHK008 and CHK009 failed on first reading: the spec named start shifts as a planted change while also reporting each
  note's tick. The start shift was replaced by a channel change, and FR-004 now says start times locate a note and are not
  inputs. Both items then ticked.
