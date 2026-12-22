# Tasks: Melody metrics in plan auditions, re-fitted motifs and a restricted screen (MG-2304)

**Input**: spec.md, plan.md, data-model.md, contracts/plan-diff-and-screen.md
**Feature CTest regex**: `^backlog\.r8_031\.ac0[1-3]$`; targeted with `^cli\.r6_studio_screen$`, `^cli\.r6_studio_plan$`,
`^core\.mgl_theme_follow$`, `^governance\.interface_index$`
**Planted faults** (each must turn a test red):
- PF-1: plan diff computes "after" with seed 1 whatever `--seed` says -> ac01's same-seed zero-delta case fails.
- PF-2: melody rows filtered by id prefix `melody.` instead of registry category -> ac01's row list (registry order,
  category melody) differs.
- PF-3: the track restriction filters the references too -> the bass-copy case is clear on `--tracks Bass`; ac03 fails.
- PF-4: `restricted_to` written always (empty) -> ac03's unrestricted byte-identity check fails.
- PF-5: `--features` accepted in top mode -> ac03 expects `screen.features_mode`.
- PF-6: the US2 plans compiled with SNAP instead of TRANSPOSE in the asserted case -> ac02 may fail on equality (it
  asserts the 5-semitone note-for-note shift first, which fails at once).

## Phase 1: Setup

- [ ] T001 Add fixtures in tests/fixtures/mg2304/: `steps.mgl` (Lead motif of seconds), `leaps.mgl` (same plan, motif of fourths and fifths), `copy-song.mgl` (Bass copies the reference line, Lead original), `refs.json` (one reference with provenance "original" holding the copied line).
- [ ] T002 Register `backlog.r8_031.ac01` and `backlog.r8_031.ac03` in tests/cli/CMakeLists.txt beside `cli.r6_studio_screen` (line 1408), as cmake -P scripts tests/cli/studio/mg2304/mg2304_plan_diff.cmake and mg2304_screen.cmake with `-DWS=$<TARGET_FILE:midigenesis_ws>`, `-DFIXTURES=${PROJECT_SOURCE_DIR}/tests/fixtures/mg2304`, `-DWORK=...`, the PATH/QT_PLUGIN_PATH environment and PASS_REGULAR_EXPRESSION "mg2304_plan_diff: OK" / "mg2304_screen: OK".
- [ ] T003 Register `backlog.r8_031.ac02` in tests/generators/CMakeLists.txt as `mg_test_program(mg_core_tests mg2304_motif_transpose_check tests/core_standalone/mg2304_motif_transpose_check.cpp)` with PASS_REGULAR_EXPRESSION "mg2304_motif_transpose_check: OK".

## Phase 2: User Story 1 - plan change audition (P1)

- [ ] T004 [US1] Write tests/cli/studio/mg2304/mg2304_plan_diff.cmake: import steps.mgl with `plan apply --seed 7`; `plan diff --mgl steps.mgl --seed 7 --melody-metrics --json` gives every delta 0; `plan diff --mgl leaps.mgl --seed 7 --melody-metrics` gives `melody.stepwise_ratio` after < before; rows are exactly the registry's melody-category ids in order (read from `studio metrics` catalogue or a fixed list in the script); without the flag the output equals a stored golden of today's diff (PF-1, PF-2).
- [ ] T005 [US1] In src/cli/studio/studio_plan.cpp `cmdPlanDiff` (line 316): when `inv.params["melody_metrics"].asBool()`, compute `analysis::computeSymbolicMetrics(head->envelope.score)` and of `p->proposed.score`, keep values whose `analysis::findMetricSpec(id)->category == MetricCategory::Melody`, and write `out["melody_metrics"]` = {seed, rows[{metric, before, after, delta, unknown_before, unknown_after}]} ("delta number|null (after - before; null when either side is unknown)"); add the flag to the diff params schema and the block as optional in `diffOutput` (line 482).

## Phase 3: User Story 3 - restricted screen (P1)

- [ ] T006 [US3] Write tests/cli/studio/mg2304/mg2304_screen.cmake: copy-song screened `--mode all_voice` gives a hit; `--tracks Lead` clear; `--tracks Bass --features contour` a hit with only the contour entry; `--tracks Nope` refused with `[screen.unknown_track]`; `--tracks Drums` with `[screen.no_pitched_track]`; `--tracks ""` and `--tracks Bass,Bass` with `[screen.tracks]`; `--features pitch` with `[screen.features]`; `--features contour` in top mode with `[screen.features_mode]`; unrestricted output byte-equal to the run before the change (golden) (PF-3, PF-4, PF-5).
- [ ] T007 [US3] Add `std::vector<std::string> tracks; std::vector<SimRepr> features;` to `ScreenOptions` (include/midigenesis/analysis/originality_screen.h:62) and in src/analysis/originality_screen.cpp `originalityScreenJson`: validate ("1..32 names, each 1..128 bytes", exact and case-sensitive, unique; features unique, all_voice only), build a filtered copy of the candidate before any mode, use `features` in place of the fixed `{Interval, Contour}` list (line 507) when given, and write `restricted_to` only when a restriction is set; references untouched.
- [ ] T008 [US3] Read `--tracks` and `--features` (comma-separated) in src/cli/studio/studio_screen.cpp `cmdScreen` (line 121) into the options; add both to the params schema (~line 168) and `restricted_to` as optional to the output schema.
- [ ] T009 [US3] Add `screenTracks` and `screenFeatures` (default empty) to the bundle options in include/midigenesis/export/package.h (line 188) and copy them into `screenOptions` in src/export/package.cpp (line 1521); add a bundle case to mg2304_screen.cmake only if a CLI export path sets the screen, else cover it in the core part of ac03 by calling the bundle writer from tests/core_standalone/mg2304_motif_transpose_check.cpp is not used: add a short core check `screen_bundle` section to mg2304_screen via the existing export command when available, otherwise leave the bundle field to its unit check in T010.
- [ ] T010 [US3] Add a core assertion in tests/core_standalone/mg2304_motif_transpose_check.cpp that `originalityScreenJson` with `options.tracks = {"Lead"}` on the copy-song composition returns `restricted_to.tracks == ["Lead"]`, the same call the bundle makes.

## Phase 4: User Story 2 - transposed motif (P2)

- [ ] T011 [US2] Write tests/core_standalone/mg2304_motif_transpose_check.cpp: compile (mgl) a plan with a 2-bar Lead motif over | C | F | G | C | and the same plan with chords up a fourth and `FOLLOW HARMONY ... TRANSPOSE`; assert the Lead notes differ by exactly +5 semitones note for note, then `melody.motif_recurrence` from `computeSymbolicMetrics` on a copy holding only the Lead track is equal to 6 decimals; print the SNAP value without asserting (PF-6). If the equality fails, stop and report to research (FR-002); no metric change.

## Phase 5: Polish

- [ ] T012 Document `plan diff --melody-metrics`, `screen --tracks/--features` in docs/cli/README.md; run the targeted tests; confirm `cli.r6_studio_screen` and `cli.r6_studio_plan` goldens unchanged and no registry row or metric value changed.

## Dependencies

T001-T003 first. US1 (T004-T005), US3 (T006-T010) and US2 (T011) are independent of each other. T012 last.

## Parallel examples

T005 with T007; T011 beside either.

## Implementation strategy

MVP is US1. Proposed split: MG-2304a = US1 + US2 (about 2 h), MG-2304b = US3 (about 2 h).
