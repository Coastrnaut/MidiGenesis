# Requirements Quality Checklist: unsupported-word notice (MG-2207)

**Purpose**: Unit tests for the requirements of the unsupported-word notice
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done.

## Requirement Clarity

- [x] CHK001 Is "word" defined precisely enough that two readers split the same prompt the same way? [Clarity, Spec §FR-002]
- [x] CHK002 Is "unsupported" defined by an objective rule rather than by a judgement of meaning? [Clarity, Spec §FR-001]
- [x] CHK003 Is the set of compared facts of the compiler's reading listed in full? [Completeness, Spec §FR-004]
- [x] CHK004 Is the exact notice text, including quoting, separators and the empty case, specified? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK005 Is the placement "beside the plan" consistent between the scenarios, FR-005/FR-006 and the Assumptions? [Consistency, Spec §FR-005]
- [x] CHK006 Do the byte-identity requirements (FR-007, FR-010, SC-003) agree with the clarification that the notice is not stored? [Consistency, Spec §Clarifications]

## Scenario and Edge Case Coverage

- [x] CHK007 Are repeats, letter case, common words, genre phrase words and combined words covered? [Coverage, Spec §Edge Cases]
- [x] CHK008 Is the behaviour with a model-made plan and with --preset/--key/--tempo overrides stated? [Coverage, Spec §Edge Cases]
- [x] CHK009 Is the very long prompt case bounded with a stated limit and notice? [Edge Case, Spec §FR-011]

## Acceptance Criteria Quality

- [x] CHK010 Is the acceptance test named, and is its planted fault (notice dropped) stated with the expected failure? [Measurability, Spec §FR-009]
- [x] CHK011 Are SC-001..SC-003 countable (0 missing, 0 extra, 0 differences)? [Measurability, Spec §SC-001]

## Non-Functional and Constraints

- [x] CHK012 Are offline operation, no provider contact and the Qt-free core stated as requirements? [Completeness, Spec §FR-008]
- [x] CHK013 Is the relation to the brief unused-word list (MG-3110) stated as an assumption, with no dependency? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
