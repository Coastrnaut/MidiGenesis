# Motif Report Requirements Checklist: returns and distractors (MG-3046)

**Purpose**: Unit tests for the requirements of the returns-and-distractors check
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement quality met; it does not mean the code is done.

## Completeness

- [x] CHK001 - Are all three return kinds and their allowed report types named? [Completeness, Spec §US1-AS1]
- [x] CHK002 - Are all six distractors defined by the property each keeps and breaks? [Completeness, Spec §US1-AS2, Research R2]
- [x] CHK003 - Are the three planted runs and the problem each must raise stated? [Completeness, Spec §US2]

## Clarity

- [x] CHK004 - Is "inside a distractor span" defined as a start tick rule? [Clarity, Spec §Clarifications]
- [x] CHK005 - Is "motif report" tied to one named report schema? [Clarity, Spec §Assumptions]
- [x] CHK006 - Are the transposition amount and the rhythm alteration given exactly? [Clarity, Spec §Clarifications]

## Consistency

- [x] CHK007 - Do the planted runs in the spec and the contract agree? [Consistency]
- [x] CHK008 - Is the "no change to the theme search" constraint consistent with FR-005 (no tuning)? [Consistency, Spec §FR-004, §FR-005]

## Coverage

- [x] CHK009 - Are source hits, dropped inverted duplicates and the two-note minimum covered? [Edge Case, Spec §Edge Cases]
- [x] CHK010 - Is determinism of the report required? [Coverage, Spec §US1-AS3]

## Non-Functional and Honesty

- [x] CHK011 - Are Qt-free, offline and no golden change stated? [Non-Functional, Spec §FR-004, §SC-004]
- [x] CHK012 - Is a matched distractor required to fail and be reported rather than hidden? [Honesty, Spec §FR-005]
- [x] CHK013 - Is the theme required to be original? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
