# Re-check checklist: After a local repair the global checks run again on the whole song

**Purpose**: Review whether the requirements pin down "whole song" and what a false proof looks like
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer found the requirement well written; it does not mean the work is done.

## Clarity

- [x] CHK001 Is the set of global checks listed by kind? [Clarity, Spec Background, FR-001]
- [x] CHK002 Is "local repair" defined with its track and bars? [Clarity, Spec Background]
- [x] CHK003 Is the moment of the re-check fixed relative to keeping the song? [Clarity, Spec FR-001]

## Coverage

- [x] CHK004 Are a break on another track and a break of a whole-song field both required cases? [Coverage, Spec US1]
- [x] CHK005 Is a harmless repair a required case, so that refusing everything cannot pass? [Coverage, Spec FR-004]
- [x] CHK006 Is a repair that makes no song covered? [Edge case, Spec Edge Cases]
- [x] CHK007 Is a check that failed already before the repair kept apart from a broken one? [Consistency, Spec Edge Cases, FR-003]

## Honesty

- [x] CHK008 Is the planted fault of the ledger a named criterion? [Traceability, Spec FR-005, SC-003]
- [x] CHK009 Does the spec say which part existed before this feature? [Honesty, Spec Background]
- [x] CHK010 Are repairs outside this proof named? [Scope, Spec Assumptions]

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
- Reviewed 2026-12-21 against spec and plan: 10 of 10 met.
