# Error-Message Contract Checklist: MG-3751

**Purpose**: Unit tests for the requirements of the chart-replace refusal messages and the request example
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is a message requirement stated for each of the F#8 cases (a), (b) and both crossing variants of (c)? [Completeness, Spec §FR-001..FR-004]
- [x] CHK002 - Are the request fields that the help must show listed? [Completeness, Spec §FR-007]
- [x] CHK003 - Is the stale-but-present `source_sha256` case covered separately from the missing case? [Completeness, Spec §FR-002]

## Requirement Clarity

- [x] CHK004 - Is "line" defined (which file, 1-based, where the field starts)? [Clarity, Spec §Clarifications, FR-006]
- [x] CHK005 - Is the position notation (`lanes[I].notes[J]`, 0-based or 1-based) defined? [Clarity, Spec §Key Entities]
- [x] CHK006 - Are the units of the crossing-note values in a hint stated? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK007 - Are exit codes consistent with MG-3749 (2 for `source`, 5 for rule refusals)? [Consistency, Spec §Edge Cases]
- [x] CHK008 - Is the MCP path consistent with the CLI path apart from the line prefix? [Consistency, Spec §Assumptions]

## Scenario and Edge Case Coverage

- [x] CHK009 - Is the case of a position that has no line (missing field) covered? [Edge Case, Spec §Edge Cases]
- [x] CHK010 - Is the case of several wrong notes in one request covered? [Edge Case, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK011 - Can SC-001 and SC-002 be checked from exit codes and message text alone? [Measurability, Spec §SC-001, SC-002]
- [x] CHK012 - Is "filled as the help says" defined well enough that the example can be run without guessing? [Measurability, Spec §FR-007]

## Dependencies and Assumptions

- [x] CHK013 - Are the existing refusal codes kept so current callers still match them? [Dependency, Gap]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
