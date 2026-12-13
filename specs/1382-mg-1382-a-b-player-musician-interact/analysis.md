# Analysis: spec, plan and tasks of MG-1382

| ID | Category | Severity | Location | Summary | Disposition |
| --- | --- | --- | --- | --- | --- |
| C1 | Coverage | LOW | spec SC-001 | five key presses count one key for the answer Yes | accepted; the question box offers a letter for each answer |

Coverage: FR-001 T003, T006; FR-002 T002, T008, T009; FR-003 T003, T005; FR-004 T006; FR-005 T006; FR-006 T005, T006;
FR-007 T007; FR-008 T001. 8 of 8 requirements have a task. No conflict with the constitution. 0 critical, 0 high, 0 medium,
1 low.

## 2026-12-13

Checked again after the code was written.

Checklist: all ticks read against the spec and confirmed. Analysis: 8 of 8 requirements have a task; no contradiction.
Code: the four keys, the question with No as its first and Escape answer, the refusals and the single new version are
found in `ab_audition_panel.cpp`, `compare_dock.cpp` and `studio_shell.cpp`; no other part of the window uses the
three new keys. No open gap was found.

The list of keys has moved to `tools/repo_check/data/ux/keyboard.md`; its four rows are there. T012 stays open: the
tests were never run and nobody has tried the window by hand.

Converge, run once more on its own: 8 requirements, the 8 user-story scenarios, 11 edge cases read
line by line in the code. Looked at a second time, because a first reading passes over them easily: the question
closed with the window, another song opened while it is open, and the outcome line after Yes (nothing clears it before
the person can read it). All three hold. No new task.

A named test for each half of every MUST. FR-001 and the outcome texts: keyboardAccept. FR-002, the list of keys:
studio2TableMatchesLiveMap. FR-004, No first: acceptQuestionDefaultsToNo. FR-006, another branch or a closed dock:
acceptAfterChange. Missing until today, now written: the pause with the same key, stop returning to the start bar, the
keys outside the panel, the key in each button's description and a changed key (T017 to T020); the refusals for a lock, a
newer edit and a stale version; the free keys in the Studio 2.0 window (the old conflict test looks at the classic
window, which has no A/B panel); the studio window showing the new version.
