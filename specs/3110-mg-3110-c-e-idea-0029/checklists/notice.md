# Notice checklist: A song from a brief names the words it did not use

**Purpose**: Review whether "unused", the note and its limits are pinned down
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer found the requirement well written; it does not mean the work is done.

## Clarity

- [x] CHK001 Is "unused word" defined so that two readers agree? [Clarity, Spec Background, FR-002]
- [x] CHK002 Is it stated what belongs to the plan? [Clarity, Spec Background]
- [x] CHK003 Are common words told apart from unused ones? [Clarity, Spec FR-003]
- [x] CHK004 Are order, repetition and the shortened line fixed? [Clarity, Spec FR-001, Edge Cases]

## Consistency and coverage

- [x] CHK005 Is the case of an option that replaces a word covered? [Coverage, Spec FR-004]
- [x] CHK006 Are two words for one thing, titles and mood words covered? [Edge cases, Spec Edge Cases]
- [x] CHK007 Is the unchanged output without unused words required? [Consistency, Spec FR-001]
- [x] CHK008 Is the longest brief covered by a time limit? [Coverage, Spec SC-003]

## Honesty

- [x] CHK009 Are the planted composers named? [Measurability, Spec SC-004]
- [x] CHK010 Is it stated where the words go? [Privacy, Spec FR-006]

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
- Reviewed 2026-12-21 against spec, plan and contracts/unused-words.md: 10 of 10 met.
