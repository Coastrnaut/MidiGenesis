# Checklist: what the person sees (MG-5376)

**Created**: 2026-12-31. The boxes are for the reader who checks the spec against the acceptance.

- [x] CHK001 Is it said for each action which two versions are compared? [Spec FR-001, FR-002]
- [x] CHK002 Is it said what a proposal is compared with when main has moved on? [Spec US2 scenario 2]
- [x] CHK003 Are an empty difference and an unreadable version told apart? [Spec FR-003, FR-004]
- [x] CHK004 Is it said that the rejection doesn't depend on the comparison? [Spec FR-004]
- [x] CHK005 Is it said where the field is absent? [Spec FR-005]
- [x] CHK006 Is each acceptance sentence covered by a requirement and a test? [Spec FR-001 to FR-005, tasks T001 to T003]

## Added on 2026-12-31 after clarify and plan (for an independent reader)

- [x] CHK007 Is it defined what counts as a changed note, or where that is defined? [Clarity, Assumptions]
- [x] CHK008 Are the first version of a branch and an undo that changed no note covered? [Edge Case, Spec §Edge Cases]
- [x] CHK009 Is it required that the comparison stores and sends nothing, also in a dry run? [Completeness, Spec §FR-006, Clarifications]
- [x] CHK010 Is it said which other commands stay without the lists, and why? [Scope, Clarifications]
- [x] CHK011 Do the spec and the contract agree on the names and the order of the parts of the field? [Consistency, Contract]
