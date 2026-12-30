# Checklist: criterion T05

**Purpose**: are the requirements for criterion T05 complete, clear and consistent?
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

A box is ticked by an independent reader: it says that the requirement is written well enough, not that the code is done.

- [ ] CHK001 Are "registered test" and "release quality report" explained? [Clarity, Spec Background]
- [ ] CHK002 Is it said exactly which tests T05 names afterwards? [Clarity, Spec FR-001]
- [ ] CHK003 Is it said openly that T05 promises less than before, and why? [Completeness, Spec Clarifications]
- [ ] CHK004 Is it required that a missing, failed or not run test still fails T05? [Completeness, Spec FR-003, US2]
- [ ] CHK005 Is there a requirement that stops the same fault from coming back in T05? [Completeness, Spec FR-004]
- [ ] CHK006 Is it said what may change in the report in the repository and what may not? [Clarity, Spec FR-006, Clarifications]
- [ ] CHK007 Is it said what happens when the list of registered tests is missing or cannot be read? [Edge Case, Spec Edge Cases]
- [ ] CHK008 Are the other criteria clearly out of scope? [Scope, Spec FR-005, Clarifications]
- [ ] CHK009 Can each success criterion be read from a test log, with no run that puts the old fault back? [Measurability, Spec SC-001..SC-004]

## Notes

- Boxes stay open until an independent reader has judged each item (tick rule, 2026-12-26).
