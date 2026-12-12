# Fairness and provenance requirements: A fair pair of candidates from one seed

**Purpose**: Are the fairness and record rules written well enough to build?
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written, not that the code is done.

## Completeness

- [x] CHK001 Are all inputs of a fair request listed? [Completeness, Spec FR-001]
- [x] CHK002 Is it stated what each candidate's record must hold? [Completeness, Spec FR-003]
- [x] CHK003 Are the settings that may differ named? [Completeness, Spec Assumptions]

## Clarity

- [x] CHK004 Is "fair" defined by fields that can be checked? [Clarity, Spec FR-006]
- [x] CHK005 Is it clear which side has the setting? [Clarity, Spec FR-004]
- [x] CHK006 Is the wording for a missing seed given? [Clarity, Spec US2]

## Coverage

- [x] CHK007 Are partial failure and equal results covered? [Coverage, Spec Edge Cases]
- [x] CHK008 Is feedback during the request specified? [Coverage, Spec Edge Cases]
- [x] CHK009 Are candidates made earlier or elsewhere covered? [Coverage, Spec US2, Clarifications]

## Consistency and limits

- [x] CHK010 Do the success criteria agree with the fairness rule? [Consistency, Spec SC-001, SC-003]
- [x] CHK011 Is the command line clearly out of scope? [Scope, Spec Assumptions]

## Notes

- `/speckit-implement` reads these markers and does not change them.
- Review 2026-12-12 (feature agent): 10 of 11 met as written; CHK008 (feedback during the request) was a gap and the spec now has an edge case for it.
