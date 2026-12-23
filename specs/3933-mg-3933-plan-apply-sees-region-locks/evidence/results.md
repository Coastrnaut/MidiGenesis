# MG-3933: test run and planted faults

22 and 23 December 2026, Windows, Release. The programs were built from a local test branch: main, the lock features of the same day and switches for the
planted faults (`MG_PLANT`), which are not on this branch. Without a switch the programs run as built from the branches. feat/locks-central was in
it at ae6205cfea, feat/locks-follow-up at df8baf8c6c. The composer workbench, the plan editor and the plan bridge were built and run again with
feat/locks-central at 10296d666f.

## Tests

The tests of quickstart.md, no switch.

| Test | Result | Seconds |
|---|---|---|
| `core.composer_workbench_standalone` | passed | 0.10 |
| `core.workspace_plan_bridge_standalone` | passed | 0.15 |
| `test_composer_workbench` | passed | 6.25 |
| `test_composer_workbench_core` | passed | 1.18 |
| `test_mgl_editor` | passed | 1.85 |
| `test_mgl_editor_support` | passed | 0.15 |

## Planted faults

Each fault was switched on for one run of the tests that have to catch it, and was off again afterwards. "Rows" are the data rows of a
test function that failed; the first failing assertion is quoted.

| Fault | What is changed | For | What failed | First failing assertion |
|---|---|---|---|---|
| 3933a | `compositionHasLocks` does not see region locks | AC-1 | `detectsLocks` | 'mgl::compositionHasLocks(c)' was false |
| 3933a | the same | AC-1 | `regionLockStopsThePlan` | '!p.previewPlan()' was false |
| 3933a | the same | AC-1 | `loadPlanKeepsRegionLock` | 'wbp.loadPlanText(otherLead, 5)' was false (workbench.bad_plan: the change touches locked material, so nothing was saved. Unlock it first, or leave it out) |
| 3933b | the workbench compares without bars and without the lock rule | AC-2 | `composer_workbench_check.cpp` | !refused.ok && refused.diagnostics.size() == 1 (line 75) |
| 3933b | the same | AC-2 | `lockDigestTracksLockedBars` | 'wb::lockDigest(inside) != was' was false |
| 3933b | the same | AC-2 | `lockedBarsRefuseProposals` | '!pv.ok && !pv.candidate' was false |
| 3933b | the same | AC-2 | `comparisonNamesTheRegionLock` | '!wbp.compareSelected()' was false |
| 3933c | `sameMusic` counts a region lock as music, so that locking bars in a song folder detaches the plan | FR-010 | `workspace_plan_bridge_check.cpp` | sameMusic(locked, compiled) (line 138) |
| 3933c | the same | FR-010 | `comparisonNamesTheRegionLock` | 'wbp.generateProposals()' was false (workbench.plan_detached: the plan is detached (manual edit: Lock bar 3); compile or re-attach it first) |

## A real fault found by a test

`comparisonNamesTheRegionLock` failed in a song folder: locking bars detached the plan, and the workbench refused every proposal. The fault is on main
today. It was corrected in this feature (FR-010).

## Plan commands and fix preview

197 tests, mostly of `mgl.`, `cli.mgl`, the fix preview and the scoped evidence checks. The local build has no program for 49 of them and the shared build of
batch Q (8aff65a9b8) is write-protected, so each ran where it could. 191 passed. `mgl.served_guide_examples_lint_clean` needs a file of one build and a
program of the other; run by hand with both, it passed. Five evidence tests of other features could not run in the shared folder, because it is no Git
repository: `evidence.r7_oracle_runner`, `evidence.r7_op_plan`, `evidence.mg3585_record_planted`, `evidence.mg3586_e43_fixture_planted`,
`evidence.mg3587_validity_cards_planted`.

## The wide run

350 tests that load a song or use locks ran in the shared build of batch Q at 8aff65a9b8 on 22 December. 336 passed. Twelve of the 14 failures are
tests that were corrected afterwards on this branch or on feat/locks-follow-up: that build holds an older state of both. With the corrections these
twelve pass in the local build. The other two belong to other features: `backlog.mg4053.ac03_apply_rule_core` (an old test, corrected on the branch
of MG-4053) and `gui.zoom_frame_budget` (time per picture: at best 35.24 ms
in the wide run where 33 ms are allowed, on a machine at full load; a run of this test alone was still to come when this was written).

## Logs

The programs came from the local branch `wip/locks-all` (never pushed). The logs do not hold its commit; it was worked out on 23 December from the
branch's reflog and the times of the builds and logs. Every row of the tables above was compared with these logs and stands in them. They were
copied to `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/` with a SHA256SUMS file.

| Log | What | Written | Commit of `wip/locks-all` |
|---|---|---|---|
| `four.log` | the tests | 23 Dec 00:11 | `80721c93c3` |
| `plant-3933a.log` | planted fault 3933a | 23 Dec 00:12 | `80721c93c3` |
| `plant-3933b.log` | planted fault 3933b | 23 Dec 00:12 | `80721c93c3` |
| `plant-3933c.log` | planted fault 3933c | 23 Dec 00:12 | `80721c93c3` |
| `wide.log` | the wide run | 22 Dec 23:56 | shared build `8aff65a9b8` |

Of the twelve corrected tests, eleven have their later pass in `normal.log` or `four.log` and
`backlog.cap_0572.ac01_warn_tempo_key_edit_over_locks` in `five.log`.

The plan commands and the fix preview: `mgl.log` (shared build `8aff65a9b8`) and `five.log` (`80721c93c3`); together 191 of the 197 passed. No log was
saved of the run by hand of `mgl.served_guide_examples_lint_clean`; that it passed comes from the author's report.
