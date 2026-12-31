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

- [x] T008 A route for the scoped merge (window or MCP): request to the window lane (gate 4c review 2026-12-25: the request is held by MG-3969 (specs/3969-mg-3969-rhythm-guide-scoped-merge-route) in the ledger, per the lead ruling of 2026-12-22 recorded in MG-3496's notes)
  (Moved, not done. Lead ruling 2026-12-22: AC-3 moves with T008 to feature rhythm-guide-scoped-merge-route, because no
  product route calls the merge yet.)
- [x] T009 Run the tests in the owner's final test run (gate 4c review 2026-12-25: core.rhythm_guide_clauses_{delay,budget,merge,apart,regions,lag}, core.rhythm_guide and cli.beat_feel passed in gate 4c test-product.log)

## Phase 3: research's sentences of 2026-12-25 (built 2026-12-31 on feat/night-group-4)

- [ ] T010 [US3] Part `lag` of tests/core_standalone/rhythm_guide_clauses_check.cpp: the three cases of FR-005, a bass before the kick, straight
  sixteenths, no kick. Wrong programs they catch: only half of the bass notes counted (eighth-note bass: none); ms taken at the first
  kick alone (25.0 instead of 25.0 to 50.0); ticks only (30 ms over two tempos: none); a bass before the kick called no lag.
- [ ] T011 [US3] Part `regions`: a region with one locked eighth and one with all locked. Wrong program they catch: "nothing to swing" for a
  region that is locked.
- [ ] T012 [US2] tests/cli/beat_feel.cmake: `bass-lag` on an eighth-note bass 24 ticks late and on one before the kick (the words a person
  sees); the drum part with and without `--bass-budget` is the same.
- [ ] T013 `measureBassLag` and `swingRegions` in src/generators/textures/rhythm_guide.cpp, the lines in src/cli/main.cpp.
- [ ] T014 Run the feature regex in a build. No golden changes (beat_feel.cmake reads the lines by their start); lists to renew: one row for the new
  sort in tests/core_standalone/order_sites.tsv (done).

T010 to T013 are in the code; no gate has run them yet, and they stay open until an outside reader has read them.

First run 2026-12-31 (logs C:/GIT/MidiGenesis-tmp/group-logs/g4p1/): test-1.log showed three red lines of cli.beat_feel: a backslash in the written songs. Fixed in the test; test-2.log green.
