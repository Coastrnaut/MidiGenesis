# Numbers and identity in merges: requirements quality checklist

**Purpose**: are the requirements about equal numbers, equal items and later merges complete and clear?
**Created**: 2026-12-13

A tick says that the requirement is written well enough, not that the code is done.

## Items

## Questions added in the run of its own (2026-12-13)

- [ ] CHK001 Is it stated for each kind of item whether two new ones can be mixed up? [Completeness, Spec What can have the same number]
- [ ] CHK002 Is it defined which of two items keeps its number? [Clarity, Spec FR-003]
- [ ] CHK003 Is it defined with checkable facts when two new tracks are the same track? [Clarity, Spec FR-007]
- [ ] CHK004 Are all places named that have to follow a new number? [Completeness, Spec FR-004]
- [ ] CHK005 Is the choice of the new channel defined, also when none is free? [Edge Case, Spec FR-005]
- [ ] CHK006 Is it defined which merges must stay byte-identical? [Measurability, Spec FR-006]
- [ ] CHK007 Are later merges in both directions covered? [Coverage, Spec FR-008]
- [ ] CHK008 Is it defined what happens with items that were left out of a partial merge? [Coverage, Spec Edge Cases]
- [ ] CHK009 Are candidates of an assistant, whole or in part, covered by the same rules? [Gap, Spec FR-009]
- [ ] CHK010 Is it defined what happens when remembered numbers are missing or unreadable? [Edge Case, Spec Edge Cases]
- [ ] CHK011 Is it defined how a merged song behaves in an older program? [Gap, Spec Edge Cases]
- [ ] CHK012 Do the rules for locked music agree with those of MG-384 and MG-3557? [Consistency, Spec Edge Cases]
