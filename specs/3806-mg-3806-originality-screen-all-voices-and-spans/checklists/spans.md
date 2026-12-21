# Spans Checklist: Originality screen over all voices, with both matched spans

**Purpose**: Check the quality of the requirements on spans, reuse and baseline before implementation
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement good enough. It does not mean that code exists.

## Requirement Completeness

- [x] CHK001 Are the three parts of the minimum span (notes, beats, pitches) given as numbers? [Completeness, Spec §FR-003]
- [x] CHK002 Is the tolerance for changed notes given, both in a row and in total? [Completeness, Spec §FR-003]
- [x] CHK003 Are the voices and tracks that the combined mode reads listed for the song and for the reference? [Completeness, Spec §Clarifications]
- [x] CHK004 Is it stated what a hit shows for each of the two places? [Completeness, Spec §FR-004]
- [x] CHK005 Is it stated what the report does with places beyond its limit? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK006 Is it clear in which song the beats of a span are counted? [Clarity, Spec §Clarifications]
- [x] CHK007 Is "reuse" told apart from a reference hit without room for doubt? [Clarity, Spec §FR-006]
- [x] CHK008 Is it clear that bars are counted from 1 and that the last bar is included? [Clarity, data-model.md]

## Requirement Consistency

- [x] CHK009 Do "the top mode does not change" and "the exported file gets a baseline" agree? [Consistency, Spec §FR-002, §FR-008]
- [x] CHK010 Is the outcome rule consistent with the hit fields of the older rows in the combined report? [Consistency, contracts/combined-screen.md]

## Acceptance Criteria Quality

- [x] CHK011 Can each success criterion be decided by a number or an exact bar? [Measurability, Spec §SC-001 to §SC-005]
- [x] CHK012 Is there a failure named for each acceptance point of the ledger that a planted case can show? [Measurability, Spec §User Stories]

## Scenario and Edge Case Coverage

- [x] CHK013 Are held notes and two-note figures addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 Is the behaviour for added and removed notes stated as a limit? [Coverage, Spec §Edge Cases]
- [x] CHK015 Are a song without pitched notes, an empty reference and a run without references addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK016 Is it required that the screen stays offline, read-only and repeatable? [Non-Functional, Spec §FR-009]
- [x] CHK017 Is it required that the report claims no judgement of rights, and that the baseline never decides? [Non-Functional, Spec §FR-008, §FR-009]
- [x] CHK018 Is the material of the tests limited to synthetic songs? [Dependency, Spec §FR-010]

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
- Review 2026-12-21, item by item against spec, plan, data model and contract: CHK001, 002, 006 clarification 1; CHK003
  clarification 3; CHK004 FR-004; CHK005 FR-007 (64, rest counted); CHK007 FR-006 and clarification 4; CHK008 data
  model; CHK009 FR-002 names the exception; CHK010 the contract's `below_minimum_span` row and clarification 2; CHK011
  counts and exact bars; CHK012 one planted case per story; CHK013 to CHK015 edge cases; CHK016 to CHK018 as cited.
