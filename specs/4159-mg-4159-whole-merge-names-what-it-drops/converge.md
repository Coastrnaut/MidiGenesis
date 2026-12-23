# Converge: MG-4159 (2026-12-22, slot 1, branch fix/mg-4158-4159-lost-edits)

Result: converged; no task appended. Tests `backlog.mg4159.ac01..ac04` and `backlog.mg4159.ac02_window` pass on the slot
build (test65.log, test67.log in the slot-1 scratch folder); the four CLI tests fail on the build before the fix (empty
taken and left_out, exit 0, no conflict, no refusal), which is the planted fault of SC-005.

| Item | Met by (code) | Test |
|---|---|---|
| FR-001 whole song takes chords, sections (taken / conflict / kept when locked) | src/workspace/selective_merge.cpp:698 (`wholeSong`), :708, :722, decide() with the chord and section locks | ac01 (chord:1920, section:4 taken), ac03 (conflicts), ac02_window |
| FR-002 settings taken or named (`both_changed`, `locked`) | selective_merge.cpp:789-810 (settings through takeWhole :750-760, lock and heard-as-before trial) | ac01 (setting:pad_bass_guard taken), ac03 (`both_changed`) |
| FR-003 outside the scope named | selective_merge.cpp:699-701 (outsideScope), :709, :723, :736; takeWhole :753 | ac02 (--bars, --track), ac02_window |
| FR-004 preview = apply | src/workspace/merge_action.cpp:194-202 (one report for both); the CLI dry run applies to a copy | ac01 (taken and left_out equal) |
| FR-005 the window | src/gui/merge_dialog.cpp:48 (label), :133-136 (nothing taken), status lists left_out | ac02_window |
| FR-006 nothing taken refused | merge_action.cpp:159-162, :183, :201-210; src/cli/studio/studio_core.cpp:230 (exit 7); help src/cli/studio/studio_branch.cpp:566 | ac04 (dry run and apply), core.r6_studio_branch (`--bars 3-3`, `*=keep_current`) |
| FR-007 what a setting is | selective_merge.cpp:792-795 | ac01 |
| SC-001 / AC-1 | as FR-001, FR-002, FR-004 | ac01 |
| SC-002 / AC-2 | as FR-003, FR-005 | ac02, ac02_window |
| SC-003 / AC-3 | as FR-001 (decide), FR-002 | ac03 |
| SC-004 / AC-4 | as FR-006 | ac04 |
| SC-005 planted | each test's planted step; the CLI tests against the pre-fix build | all four fail there |

Gaps left (coverage only, named in analysis.md C1 and C2): no acceptance test changes an intent constraint
(`constraint:<id>` naming) or a setting the lock trial refuses (`locked`); both paths run the same code as tested items.

Effects on other tests: a promotion is a whole-song merge, so it now keeps the candidate's chords, sections and settings.
The journeys goldens changed for that reason (tests/journeys/r6/goldens/cli.txt and mcp.txt, hashes only: the promoted
song now has its 80 chords and 6 sections). In core.r6_studio_branch, a merge that takes nothing (`--bars 3-3`) and a merge
whose every question is kept (`*=keep_current`) were refused as `ws.merge.nothing_taken` at 1614154549; the lead's ruling
of 2026-12-22 (below) takes that refusal out again and restores the older case.

Checklists: checklists/merge.md was ticked by script before the rule of 2026-12-22 21:00; it stays as it is until a reader
who did not write it judges it.

## After the independent reading (2026-12-22, lead ruling)

- Every conflict answered "keep current" is a decision: written, the branch counts as merged, on the command line and
  in the window (spec FR-006, US3 scenario 4, US4 scenario 3; src/workspace/merge_action.cpp `answeredAny`). Tests:
  backlog.mg4159.ac03 (command line: exit 0, applied, main keeps its values, a later merge is `ws.merge.nothing`) and
  backlog.mg4159.ac03_window (tests/gui/test_studio_merge.cpp keepCurrentIsADecision); core.r6_studio_branch restored to
  "exit 0, applied". On the build before the ruling, ac03 fails at the keep_current case (the planted fault).
- FR-003, intent constraints: backlog.mg4159.ac02 adds a constraint on the branch; the whole song and `--bars 1-2` name
  `constraint:dark_mood=outside_scope` and never take it (fails on the build before MG-4159).
- FR-002, `locked`: no stored setting changes locked music or how it sounds, so this reason cannot occur for today's
  settings; backlog.mg4159.ac03 checks the other side (a setting is taken under a region lock on every track and bar).
  Spec clarification added. Open: a test of the `locked` reason needs a setting that the lock trial reads; none exists.
- A question whose only answer is keep current (the plan question, a locked item) is no choice: a merge that takes nothing
  and asks only that is still refused as `ws.merge.nothing_taken` (backlog.mg4159.ac04), and the window turns its merge
  button off the same way (src/gui/merge_dialog.cpp, rows with more than one option). Run: 18 of 18 targeted tests pass
  (slot-1 scratch test69.log).
