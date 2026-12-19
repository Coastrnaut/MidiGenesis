# Notation Export Requirements Checklist: MG-1524

**Purpose**: Requirements quality for the LilyPond and ABC export
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` = reviewer found the requirement-quality criterion met. Reviewed by the feature agent 2026-12-18; unmet items were fixed in the spec first.

## Requirement Completeness

- [x] CHK001 - Are both file names and their place in the bundle specified? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the ABC header fields and their order (K: last) specified? [Completeness, Spec §FR-002, §SC-002]
- [x] CHK003 - Are the LilyPond file's required parts (version, header, staves, clef, key, time, tempo, bar checks) listed? [Completeness, Spec §FR-003]
- [x] CHK004 - Is the musical content carried (and not carried: dynamics, articulations) stated? [Completeness, Spec §FR-004, §Clarifications]

## Requirement Clarity

- [x] CHK005 - Is "parses" defined as read-back through an ABC reader with note-by-note equality? [Clarity, Spec §US1-2, §SC-001]
- [x] CHK006 - Is "compiles without errors" defined, including the case where LilyPond is absent? [Clarity, Spec §US1-3, §Assumptions]
- [x] CHK007 - Is the rounding rule (sixteenth grid, minimum one sixteenth) quantified? [Clarity, Spec §Edge Cases]
- [x] CHK008 - Is "drum part" defined? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK009 - Do the refusal exit code in the spec and the contract agree? [Consistency, Spec §FR-006, contracts/text-notation.md]
- [x] CHK010 - Is "every note at its length" consistent with splitting overlapping notes into voices rather than cutting them? [Consistency, Spec §FR-004, §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK011 - Are success criteria countable (100% notes, exactly one K:, bar sums, 0 bytes changed)? [Measurability, Spec §SC-001..004]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are empty songs, unsupported metres and unusual scales covered? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Are tempo and metre changes covered? [Coverage, Spec §FR-004, §Clarifications]
- [x] CHK014 - Is the default (option off) behaviour required to be unchanged? [Coverage, Spec §FR-005, §US1-4]

## Non-Functional, Dependencies, Assumptions

- [x] CHK015 - Is the optional LilyPond dependency stated without a download? [Dependency, Spec §Assumptions]
- [x] CHK016 - Is the scope limited to the bundle export, with other exports named as later? [Scope, Spec §Assumptions]
- [x] CHK017 - Is determinism (no time stamps, no paths) stated? [Non-Functional, plan.md §Constraints]

## Notes

- Fixed during review: refusal exit code 6 (CHK009) and the drum definition (CHK008).
