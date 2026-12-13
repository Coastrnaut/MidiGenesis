# Analysis: MG-1396

## 2026-12-13

Checked again after the code was written.

Checklist: 6 of 6 items in genre.md and 16 of 16 in requirements.md read against the spec; all are met, no tick
changed. The only loose end is small: the spec says that a brief without a genre gives no match result, but not what
the report shows for the brief then.

Analysis: FR-001 T001; FR-002 T002; FR-003 and FR-004 T003; FR-005 T005; FR-006 T001, T005. 6 of 6 requirements have a
task and every named file exists. The contract closes the loose end of the checklist: an absent genre is reported as
null. T004 and T006 name no requirement (grammar copy and guide). 0 critical, 0 high, 0 medium, 1 low.

Converge: 6 requirements, 6 scenarios and 4 edge cases read in the parser, the JSON reader, the checker, the compiler,
analyze and the test; no new task. The list of valid ids is the one that `midigenesis presets` prints, so the hint in
the error always leads to a right answer. One thing a musician may stumble over, as decided in the spec: a brief that
says "hip hop" or another everyday name instead of a preset id or name never matches, because the table of everyday
names is not used here. T008 stays open: the test was never run.

Read again on 2026-12-13 with the rule that each half of every MUST has a test of its own. Covered before in
mgl.genre.kept_and_checked: FR-003 (the project file is written and opened again), FR-004, FR-005 with a matching and
another genre, FR-006 the report without a genre; the older plans are held by the version corpus (r6_mgl_versions).
Missing until today, now added there: FR-001 the JSON form and formatting; FR-002 the refusal for the JSON form, and
no guess when no genre is close; FR-005 a brief that states no genre. No fault in the code was found. Written, not
run.
