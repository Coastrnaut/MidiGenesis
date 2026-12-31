# Recovery Checklist: Workspace recovery report (MG-3054)

**Purpose**: Are the requirements complete and unambiguous where a wrong report would mislead the person?
**Created**: 2026-12-30 (the file was empty before). For a reader who did not build the feature; ticked only from that reader's report.

- [ ] CHK001 Is it stated that the version is read from the store again, not taken from the scan? [Clarity, Spec FR-001]
- [ ] CHK002 Is the outcome defined when that read fails? [Coverage, Spec FR-001, Edge Cases]
- [ ] CHK003 Are both checks of the match defined, with their names and order? [Completeness, Spec FR-001, FR-005]
- [ ] CHK004 Is every kind of kept thing outside the song listed, unsaved edits and unreadable sessions included? [Completeness, Spec FR-003]
- [ ] CHK005 Is it defined when a draft bundle counts as empty? [Clarity, Spec FR-003]
- [ ] CHK006 Is the wording for a list that was cut defined? [Edge Case, Spec FR-003]
- [ ] CHK007 Is a newer version from another program told apart from damage? [Consistency, Spec FR-005]
- [ ] CHK008 Does the text avoid saying that nothing was lost? [Clarity, Spec FR-006]
- [ ] CHK009 Is it defined when the text says "Recovered" and when "Opened"? [Clarity, Spec FR-006]
- [ ] CHK010 Is it stated that the report writes, sends, resumes and deletes nothing? [Completeness, Spec FR-004]
- [ ] CHK011 Is it stated that a draft's text is never in the report? [Privacy, Spec FR-003]
- [ ] CHK012 Is the open window part named, with what must happen before the feature is recorded? [Dependency, Spec Assumptions]
