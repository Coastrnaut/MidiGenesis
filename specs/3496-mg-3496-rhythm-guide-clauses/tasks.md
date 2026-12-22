# Tasks: MG-3496

## Phase 1: Standalone points (lead 2026-12-12 22:57)

- [X] T001 applyBeatFeel: delay on chosen beats apart from the swing of the small beats (AC-1, AC-4)
- [X] T002 Guided bass note budget naming dropped kicks; song route --kick-bass/--bass-budget with report lines (AC-2)
- [X] T003 mergeScoped keeps the stated range (AC-3)
- [X] T004 swingRegions marks each region done or not done (AC-5)
- [X] T005 measureBassLag reports a constant lag (AC-6)
- [X] T006 CLI beat-feel, bass-lag, generate --kick-bass/--bass-budget; README; package keys; order-site rows
- [X] T007 Tests (written and compiled, not run): rhythm_guide_clauses_check six parts; cli.beat_feel

## Phase 2: Deferred

- T008 (not done, moved): a route for the scoped merge (window or MCP). It moves with AC-3 to a feature of its own,
  `rhythm-guide-scoped-merge-route` (lead ruling, 2026-12-22). It stays open there and is no longer a task of MG-3496.
- [X] T009 Run the tests in the owner's final test run (`core.rhythm_guide_clauses_*` and `cli.beat_feel` passed in the
  full gate run 20261222T152728Z (evidence of MG-1807, revision c80b3955bc, Release, 3856 tests, 0 failed, 8 skipped))
