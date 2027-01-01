# Preview Checklist: Promotion preview with timing and conflicting edits (MG-3025)

**Purpose**: Are the requirements complete and unambiguous where a wrong preview would mislead the person?
**Created**: 2026-12-30 (the file was empty before). For a reader who did not build the feature; ticked only from that reader's report.

- [x] CHK001 (read: reads-night-2.md section 28, bd407b324b) Is it stated that the conflicts come from staging itself and not from a second rule? [Consistency, Spec FR-003]
- [x] CHK002 (read: reads-night-2.md section 28, bd407b324b) Are the reasons that a conflict may have listed? [Completeness, Spec FR-003]
- [x] CHK003 (read: reads-night-2.md section 28, bd407b324b) Is it defined what is shown for a conflict that is no note? [Completeness, Spec FR-003]
- [x] CHK004 (read: reads-night-2.md section 28, bd407b324b) Is "nothing to take" told apart from "could not be checked"? [Clarity, Spec FR-006]
- [x] CHK005 (read: reads-night-2.md section 28, bd407b324b) Is it excluded that a failed check reads as "no conflicting edits"? [Coverage, Spec FR-006]
- [x] CHK006 (read: reads-night-2.md section 28, bd407b324b) Is the meter of each side's position defined? [Clarity, Spec FR-002]
- [x] CHK007 (read: reads-night-2.md section 28, bd407b324b) Is a note that only the bar count moved told apart from a moved note? [Edge Case, Spec FR-002]
- [x] CHK008 (read: reads-night-2.md section 28, bd407b324b) Are the same change and the same new number on both sides covered? [Edge Case, Spec Edge Cases]
- [x] CHK009 (read: reads-night-2.md section 28, bd407b324b) Is it stated where and when the person sees the text, and what Enter and Esc do? [Completeness, Spec FR-005]
- [x] CHK010 (read: reads-night-2.md section 28, bd407b324b) Is it stated that nothing is stored, merged or promoted? [Completeness, Spec FR-005]
- [x] CHK011 (read: reads-night-2.md section 28, bd407b324b) Is the present text required to stay byte-identical? [Consistency, Spec FR-004]
- [ ] CHK012 Is it stated that the feature is not recorded before the window shows the text? [Dependency, Spec Assumptions]
