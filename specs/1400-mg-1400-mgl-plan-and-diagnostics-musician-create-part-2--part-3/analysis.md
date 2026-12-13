# Analysis: MG-1400

## 2026-12-13

Checked again after the code was written.

Checklist: 6 of 6 items in the theme checklist and 16 of 16 in requirements.md read against the spec; all are met, no
tick changed. CHK004 covers shorter and longer bars, but the spec does not say what happens when a short bar has so
many notes that the longest ones cannot give up enough; the code must decide that and say so.

Analysis: FR-001 T001, T002; FR-002 T002, T003; FR-003 T002; FR-004 T004; FR-005 T005; FR-006 T001, T007; SC-001 T006;
SC-002 T008. 6 of 6 requirements have a task and every named file exists. The contract answers the open point of the
checklist: the longest item gives up at most half, again and again, until the bar fits. 0 critical, 0 high, 0 medium,
0 low.

Converge: 6 requirements, 4 scenarios and 4 edge cases read in directives.cpp, compiler.cpp, lint.cpp and the test.
The fitting itself is right, also for a metre change inside the section, a theme made with FROM and a note over two
bars. One gap, closed: the list of theme statements (MG-1982) called a fitted theme "as written" and never said when
it was cut at the section end. It now says both. Nothing was run; nobody has listened to a theme whose bars were
fitted, and a theme in fast notes gets a few very short ones.

Read again on 2026-12-13 with the rule that each half of every MUST has a test of its own (all in
mgl_theme_meter_check). Covered before: FR-001 both halves, FR-002 the bars and a note over several bars, FR-005 in a
section of its own metre; the older plans without METER are held by the version corpus (r6_mgl_versions). Missing
until today, now added: FR-003 the rests, the pitches and their order (only starts and lengths were compared); FR-004
the checks against the harmony, once with the fitted length and once, as the planted case, without METER; FR-006 the
JSON form and a decompiled kept plan (only the text form was tested); and a bar that starts with a rest. No fault in
the code was found. Written, not run.
