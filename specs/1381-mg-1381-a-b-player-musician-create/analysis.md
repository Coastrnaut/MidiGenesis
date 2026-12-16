# Analysis: spec, plan and tasks of MG-1381

| ID | Category | Severity | Location | Summary | Disposition |
| --- | --- | --- | --- | --- | --- |
| U1 | Underspecification | LOW | spec FR-006 | "shown in words" is met by a list with text entries | accepted |

Coverage: FR-001 T006; FR-002 T002, T004; FR-003 T004, T010; FR-004 T005; FR-005 T002; FR-006 T006, T007; FR-007 T005;
SC-001..SC-003 T003, T010. 7 of 7 requirements have a task; no task without a requirement except the setup and compile
steps. No conflict with the constitution. 0 critical, 0 high, 0 medium, 1 low.

## 2026-12-13

Checked again after the code was written.

Checklist: all ticks read against the spec and confirmed. Analysis: 7 of 7 requirements have a task; no contradiction.
Code: FR-001 to FR-007 are found in `planElapsedSwitch`, `AbAuditionController::switchTo` and the list of the A/B
panel, and no open gap was found on this first reading.

The list of keys that T007 names has moved to `tools/repo_check/data/ux/keyboard.md`; the row for Alt+Z is there. T010
stays open: the tests were never run and nobody has tried the window by hand.

Converge, run once more on its own: one gap that the first reading missed. With "Same elapsed time", a switch while
stopped named one second, but Play then began at the start bar of the new side, which can be another second when the
tempos differ (FR-002). Fixed as T013, with a check in the test; not run.

A named test for each half of every MUST. FR-001, FR-004, FR-006: alignmentModeKeptOnReturn. FR-003:
switchKeepsPositionAtTransportBoundary, alignedStartSwitchStopCancel. FR-005: elapsedTimeLimits and the sentence in
both slots. Missing until today: the three limits of FR-002 were tested only in the rule itself, not in the player;
FR-007 was tested while playing, not while paused (changing the choice must not start anything); a choice made before
a pair is loaded; one tempo. All are in the new slot elapsedTimeInThePlayer (T014).
