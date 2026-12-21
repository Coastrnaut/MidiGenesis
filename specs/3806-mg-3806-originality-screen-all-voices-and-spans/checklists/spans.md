# Spans Checklist: Originality screen over all voices, with both matched spans

**Purpose**: Check the quality of the requirements on spans, reuse and baseline before implementation
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement good enough. It does not mean that code exists.

## Requirement Completeness

- [ ] CHK001 Are the three parts of the minimum span (notes, beats, pitches) given as numbers? [Completeness, Spec §FR-003]
- [ ] CHK002 Is the tolerance for changed notes given, both in a row and in total? [Completeness, Spec §FR-003]
- [ ] CHK003 Are the voices and tracks that the combined mode reads listed for the song and for the reference? [Completeness, Spec §Clarifications]
- [ ] CHK004 Is it stated what a hit shows for each of the two places? [Completeness, Spec §FR-004]
- [ ] CHK005 Is it stated what the report does with places beyond its limit? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK006 Is it clear in which song the beats of a span are counted? [Clarity, Spec §Clarifications]
- [ ] CHK007 Is "reuse" told apart from a reference hit without room for doubt? [Clarity, Spec §FR-006]
- [ ] CHK008 Is it clear that bars are counted from 1 and that the last bar is included? [Clarity, data-model.md]

## Requirement Consistency

- [ ] CHK009 Do "the top mode does not change" and "the exported file gets a baseline" agree? [Consistency, Spec §FR-002, §FR-008]
- [ ] CHK010 Is the outcome rule consistent with the hit fields of the older rows in the combined report? [Consistency, contracts/combined-screen.md]

## Acceptance Criteria Quality

- [ ] CHK011 Can each success criterion be decided by a number or an exact bar? [Measurability, Spec §SC-001 to §SC-005]
- [ ] CHK012 Is there a failure named for each acceptance point of the ledger that a planted case can show? [Measurability, Spec §User Stories]

## Scenario and Edge Case Coverage

- [ ] CHK013 Are held notes and two-note figures addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Is the behaviour for added and removed notes stated as a limit? [Coverage, Spec §Edge Cases]
- [ ] CHK015 Are a song without pitched notes, an empty reference and a run without references addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK016 Is it required that the screen stays offline, read-only and repeatable? [Non-Functional, Spec §FR-009]
- [ ] CHK017 Is it required that the report claims no judgement of rights, and that the baseline never decides? [Non-Functional, Spec §FR-008, §FR-009]
- [ ] CHK018 Is the material of the tests limited to synthetic songs? [Dependency, Spec §FR-010]

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
