# Numbers and identity in merges: requirements quality checklist

**Purpose**: are the requirements about equal numbers, equal items and later merges complete and clear?
**Created**: 2026-12-13

A tick says that the requirement is written well enough, not that the code is done.

## Items

## Questions added in the run of its own (2026-12-13)

- [x] CHK001 Is it stated for each kind of item whether two new ones can be mixed up? [Completeness, Spec What can have the same number]
- [x] CHK002 Is it defined which of two items keeps its number? [Clarity, Spec FR-003]
- [x] CHK003 Is it defined with checkable facts when two new tracks are the same track? [Clarity, Spec FR-007]
- [x] CHK004 Are all places named that have to follow a new number? [Completeness, Spec FR-004]
- [x] CHK005 Is the choice of the new channel defined, also when none is free? [Edge Case, Spec FR-005]
- [x] CHK006 Is it defined which merges must stay byte-identical? [Measurability, Spec FR-006]
- [x] CHK007 Are later merges in both directions covered? [Coverage, Spec FR-008]
- [x] CHK008 Is it defined what happens with items that were left out of a partial merge? [Coverage, Spec Edge Cases]
- [x] CHK009 Are candidates of an assistant, whole or in part, covered by the same rules? [Gap, Spec FR-009]
- [x] CHK010 Is it defined what happens when remembered numbers are missing or unreadable? [Edge Case, Spec Edge Cases]
- [x] CHK011 Is it defined how a merged song behaves in an older program? [Gap, Spec Edge Cases]
- [x] CHK012 Do the rules for locked music agree with those of MG-384 and MG-3557? [Consistency, Spec Edge Cases]

Reviewed 2026-12-13 against spec, plan and contract. Two gaps were found and closed in the spec before the ticks: candidates of an assistant (FR-009) and older programs (edge case).
