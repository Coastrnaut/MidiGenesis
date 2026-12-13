# Merge Safety Checklist: MG-3557

**Purpose**: requirements quality of the questions about a whole track
**Created**: 2026-12-13
**Feature**: [spec.md](../spec.md)

`[x]` means that the requirement is written well enough, not that the code is done.

## Completeness and clarity

- [x] CHK001 Is "changed" defined for a track, with each kind of change? [Clarity, Spec FR-001]
- [x] CHK002 Is the result of each answer defined for both directions? [Completeness, Spec FR-002 to FR-004]
- [x] CHK003 Is it listed what belongs to a track besides its notes? [Completeness, Spec FR-006]
- [x] CHK004 Are the cases without a question told apart from the cases with one? [Clarity, Contract]

## Edge cases and consistency

- [x] CHK005 Is a note that moved to another track covered when that other track is also taken away? [Coverage, Spec FR-005]
- [x] CHK006 Are notes with the same number on both sides covered? [Coverage, Spec FR-007]
- [x] CHK007 Is a merge of some bars defined for a whole track? [Coverage, Clarifications]
- [x] CHK008 Do the rule for locked music and the answer "take incoming" agree? [Consistency, Spec FR-003, FR-008]
- [x] CHK009 Is the changed behaviour for a track with notes only taken away named as a change? [Consistency, Spec FR-009, Clarifications]

## Measurability

- [x] CHK010 Can "never loses notes" be measured by counting? [Measurability, Spec SC-001, SC-002]
- [x] CHK011 Can "the same bytes" be checked against the program before this feature? [Measurability, Spec SC-003]
- [x] CHK012 Is it said what is not covered? [Scope, Assumptions]

## Notes

Read on 2026-12-13. Not met at first and corrected in spec.md: CHK005 (FR-005 did not say what happens when the other track is taken
away too), CHK008 (FR-003 did not say "when it is offered"), CHK009 (FR-009 did not name the one case that is new).
