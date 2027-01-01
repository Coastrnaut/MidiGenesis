# Checklist: what the person sees (MG-5376)

**Created**: 2026-12-31. The boxes are for the reader who checks the spec against the acceptance.

- [ ] CHK001 Is it said for each action which two versions are compared? [Spec FR-001, FR-002]
- [ ] CHK002 Is it said what a proposal is compared with when main has moved on? [Spec US2 scenario 2]
- [ ] CHK003 Are an empty difference and an unreadable version told apart? [Spec FR-003, FR-004]
- [ ] CHK004 Is it said that the rejection doesn't depend on the comparison? [Spec FR-004]
- [ ] CHK005 Is it said where the field is absent? [Spec FR-005]
- [ ] CHK006 Is each acceptance sentence covered by a requirement and a test? [Spec FR-001 to FR-005, tasks T001 to T003]

## Added on 2026-12-31 after clarify and plan (for an independent reader)

- [ ] CHK007 Is it defined what counts as a changed note, or where that is defined? [Clarity, Assumptions]
- [ ] CHK008 Are the first version of a branch and an undo that changed no note covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK009 Is it required that the comparison stores and sends nothing, also in a dry run? [Completeness, Spec §FR-006, Clarifications]
- [ ] CHK010 Is it said which other commands stay without the lists, and why? [Scope, Clarifications]
- [ ] CHK011 Do the spec and the contract agree on the names and the order of the parts of the field? [Consistency, Contract]
