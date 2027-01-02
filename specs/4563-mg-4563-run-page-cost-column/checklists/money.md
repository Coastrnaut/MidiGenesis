# Money Checklist: The Run page's Cost column

**Created**: 2027-01-01 | **Feature**: [spec.md](../spec.md). The boxes belong to an independent reader.

- [ ] CHK001 Is it defined what is shown for a known, an unknown, a zero and a very small amount? [Completeness, FR-001 to FR-003]
- [ ] CHK002 Is a song under way told apart from a song with an unknown cost? [Clarity, FR-004]
- [ ] CHK003 Is it said which part of the ledger's addition (cached input) isn't covered? [Scope, Clarifications]

Added by the checklist step, 2027-01-01:

- [ ] CHK004 Is it said whose amount the column shows when a song has several attempts, and that earlier paid ones aren't in it? [Clarity, FR-001]
- [ ] CHK005 Is a finished song whose record names no cost at all covered by FR-002 or by FR-004? [Conflict, FR-002, FR-004]
- [ ] CHK006 Is it said that the amount is the runner's figure and not a bill? [Clarity, Gap]
- [ ] CHK007 Is it said how an older record without cached input is counted, and that its number is then too small? [Edge Cases]
- [ ] CHK008 Does the spec name every place of the addition V-4 that stays open, and who decides? [Scope, Clarifications]
- [ ] CHK009 Are the new words for the person ("unknown", "< 0.0001") marked as waiting for the owner's yes? [Gap]
- [ ] CHK010 Can SC-001 and SC-002 be decided by comparing the column with the stored amount? [Measurability]

## Notes

- A tick means that the reader finds the requirement well written. It doesn't mean that the code is right. The builder ticks nothing.
