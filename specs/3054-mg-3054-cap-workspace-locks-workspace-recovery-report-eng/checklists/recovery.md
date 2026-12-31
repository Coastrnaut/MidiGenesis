# Recovery Checklist: Workspace recovery report (MG-3054)

**Purpose**: Are the requirements complete and unambiguous where a wrong report would mislead the person?
**Created**: 2026-12-30 (the file was empty before). For a reader who did not build the feature; ticked only from that reader's report.

- [x] CHK001 (read: reads-night-2.md section 28, bd407b324b) Is it stated that the version is read from the store again, not taken from the scan? [Clarity, Spec FR-001]
- [x] CHK002 (read: reads-night-2.md section 28, bd407b324b) Is the outcome defined when that read fails? [Coverage, Spec FR-001, Edge Cases]
- [x] CHK003 (read: reads-night-2.md section 28, bd407b324b) Are both checks of the match defined, with their names and order? [Completeness, Spec FR-001, FR-005]
- [x] CHK004 (read: reads-night-2.md section 28, bd407b324b) Is every kind of kept thing outside the song listed, unsaved edits and unreadable sessions included? [Completeness, Spec FR-003]
- [x] CHK005 (read: reads-night-2.md section 28, bd407b324b) Is it defined when a draft bundle counts as empty? [Clarity, Spec FR-003]
- [x] CHK006 (read: reads-night-2.md section 28, bd407b324b) Is the wording for a list that was cut defined? [Edge Case, Spec FR-003]
- [x] CHK007 (read: reads-night-2.md section 28, bd407b324b) Is a newer version from another program told apart from damage? [Consistency, Spec FR-005]
- [x] CHK008 (read: reads-night-2.md section 28, bd407b324b) Does the text avoid saying that nothing was lost? [Clarity, Spec FR-006]
- [x] CHK009 (read: reads-night-2.md section 28, bd407b324b) Is it defined when the text says "Recovered" and when "Opened"? [Clarity, Spec FR-006]
- [x] CHK010 (read: reads-night-2.md section 28, bd407b324b) Is it stated that the report writes, sends, resumes and deletes nothing? [Completeness, Spec FR-004]
- [x] CHK011 (read: reads-night-2.md section 28, bd407b324b) Is it stated that a draft's text is never in the report? [Privacy, Spec FR-003]
- [x] CHK012 (read: reads-night-2.md section 28, bd407b324b) Is the open window part named, with what must happen before the feature is recorded? [Dependency, Spec Assumptions]
