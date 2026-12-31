# Preview Checklist: Promotion preview with timing and conflicting edits (MG-3025)

**Purpose**: Are the requirements complete and unambiguous where a wrong preview would mislead the person?
**Created**: 2026-12-30 (the file was empty before). For a reader who did not build the feature; ticked only from that reader's report.

- [ ] CHK001 Is it stated that the conflicts come from staging itself and not from a second rule? [Consistency, Spec FR-003]
- [ ] CHK002 Are the reasons that a conflict may have listed? [Completeness, Spec FR-003]
- [ ] CHK003 Is it defined what is shown for a conflict that is no note? [Completeness, Spec FR-003]
- [ ] CHK004 Is "nothing to take" told apart from "could not be checked"? [Clarity, Spec FR-006]
- [ ] CHK005 Is it excluded that a failed check reads as "no conflicting edits"? [Coverage, Spec FR-006]
- [ ] CHK006 Is the meter of each side's position defined? [Clarity, Spec FR-002]
- [ ] CHK007 Is a note that only the bar count moved told apart from a moved note? [Edge Case, Spec FR-002]
- [ ] CHK008 Are the same change and the same new number on both sides covered? [Edge Case, Spec Edge Cases]
- [ ] CHK009 Is it stated where and when the person sees the text, and what Enter and Esc do? [Completeness, Spec FR-005]
- [ ] CHK010 Is it stated that nothing is stored, merged or promoted? [Completeness, Spec FR-005]
- [ ] CHK011 Is the present text required to stay byte-identical? [Consistency, Spec FR-004]
- [ ] CHK012 Is it stated that the feature is not recorded before the window shows the text? [Dependency, Spec Assumptions]
