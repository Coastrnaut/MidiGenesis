# Analysis: spec, plan and tasks of MG-1386

| ID | Category | Severity | Location | Summary | Disposition |
| --- | --- | --- | --- | --- | --- |
| U1 | Underspecification | LOW | spec FR-004 | the two views may be at different limits of their own length | accepted; the existing rule (the longer song decides) stays |

Coverage: FR-001 T004; FR-002 T003, T004; FR-003 T001..T003; FR-004 T006; FR-005 T005; FR-006 T004; FR-007 T003, T007;
FR-008 T002. 8 of 8 requirements have a task. No conflict with the constitution. 0 critical, 0 high, 0 medium, 1 low.

## 2026-12-13

Checked again after the code was written.

Checklist: all ticks read against the spec and confirmed. Analysis: 8 of 8 requirements have a task; no contradiction.
Code: on the time axis both songs are drawn from copies whose places are seconds with one scale, choices go back to
bars of the original song, and the beat path is unchanged. No open gap was found on this first reading.

The list of controls has moved to `tools/repo_check/data/ux/capability-map.md`. T010 stays open: the tests were never
run and nobody has tried the window by hand.

Converge, run once more on its own: one gap that the first reading missed. Going back to beats always fitted the whole
song, so a musician who had zoomed in before lost that place, although SC-002 asks for the same drawing as before. The
test switched from the fitted view only and could not see it. Fixed as T011, with a zoom before the switch in the
test; not run.

Read again on 2026-12-13 with the rule that each half of every MUST has a test of its own. Covered before in
beatAndTimeViews: FR-001, FR-002 both songs drawn again, FR-003 with one tempo change, FR-004 zooming, FR-005 bars,
FR-006, FR-007 the drawing after going back, FR-008. Missing until today, all in the new slot
marksAndChoicesOnBothAxes: FR-002 the marks between the songs; FR-003 more than one tempo change; FR-004 scrolling in
the time view; FR-005 sections and tracks; FR-007 that the beat axis uses the ticks as they are; and the edge case
that the axis stays when other versions are put in. The marks are read from the picture of the strip. No fault in the
code was found. Written, not run.
