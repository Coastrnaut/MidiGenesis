# Song Spec Checklist: A register is checked before the song is compiled, and a plan is written from a checked song spec

**Purpose**: Test the quality of the requirements on limits, the song spec and the 7 plan rules
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written; it says nothing about the implementation.

## Requirement Completeness

- [x] CHK001 Is it stated for each of the 7 rules what breaks it? [Completeness, Spec §FR-004, §FR-007]
- [x] CHK002 Are the limits of every field of a song spec stated? [Completeness, Spec §Key Entities]
- [x] CHK003 Is it stated which existing texts must stay as they are? [Completeness, Spec §FR-003, §FR-009]

## Requirement Clarity

- [x] CHK004 Is "explains" defined by the values that a message must hold? [Clarity, Spec §FR-001]
- [x] CHK005 Is "distinct" defined for refusal and late recovery? [Clarity, Spec §FR-002]
- [x] CHK006 Is "follow the spec exactly" defined field by field? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK007 Do the forbidden statements agree with what the product realises today? [Consistency, Spec §Clarifications]
- [x] CHK008 Do the section lengths of a spec agree with the plan rules in use? [Consistency, Spec §User Story 2]

## Edge Case Coverage

- [x] CHK009 Are unreadable specs, unknown engines and engines without measured limits covered? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK010 Is it stated that nothing is sent, and what the texts of a spec may not hold? [Security, Spec §FR-008, §Edge Cases]
- [x] CHK011 Is it stated what is not claimed about the quality of the songs? [Assumption, Spec §Assumptions]

## Review

2026-12-21: all items met. CHK001, CHK006 and CHK008 were not met at first; the contract got the table "What breaks a rule" and the section lengths.
