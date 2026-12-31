# Tasks: Melody metrics in plan auditions, re-fitted motifs and a restricted screen (MG-2304)

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d (C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4), tests no. 1173, 1174, 4208, 4209, 4210 and 4260 Passed. "night B3" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, block 2 (kept as reads-nightB3-fixed-1230.md, sha256 fd8a6bc80f), read at cd0451833d. Ticked by hand from that report on 2026-12-30.

**Input**: spec.md, plan.md, data-model.md, contracts/plan-diff-and-screen.md
**Feature CTest regex**: `^backlog\.r8_031\.ac0[1-3]` (ac01, ac02, ac03, ac03_bundle); targeted with `^cli\.r6_studio_screen$`, `^cli\.r6_studio_plan$`,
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

- [x] T001 (gate 32; night B3) Add fixtures in tests/fixtures/mg2304/: `steps.mgl` (Lead motif of seconds), `leaps.mgl` (same plan, motif of fourths and fifths), `copy-song.mgl` (Bass copies the reference line, Lead original), `refs.json` (one reference with provenance "original" holding the copied line).
- [x] T002 (gate 32; night B3) Register `backlog.r8_031.ac01` and `backlog.r8_031.ac03` in tests/cli/CMakeLists.txt beside `cli.r6_studio_screen` (line 1408), as cmake -P scripts tests/cli/studio/mg2304/mg2304_plan_diff.cmake and mg2304_screen.cmake with `-DWS=$<TARGET_FILE:midigenesis_ws>`, `-DFIXTURES=${PROJECT_SOURCE_DIR}/tests/fixtures/mg2304`, `-DWORK=...`, the PATH/QT_PLUGIN_PATH environment and PASS_REGULAR_EXPRESSION "mg2304_plan_diff: OK" / "mg2304_screen: OK".
- [x] T003 (gate 32; night B3) Register `backlog.r8_031.ac02` in tests/generators/CMakeLists.txt as `mg_test_program(mg_core_tests mg2304_motif_transpose_check tests/core_standalone/mg2304_motif_transpose_check.cpp)` with PASS_REGULAR_EXPRESSION "mg2304_motif_transpose_check: OK".

## Phase 2: User Story 1 - plan change audition (P1)

- [ ] T004 [US1] Write tests/cli/studio/mg2304/mg2304_plan_diff.cmake: import steps.mgl with `plan apply --seed 7`; `plan diff --mgl steps.mgl --seed 7 --melody-metrics --json` gives every delta 0; `plan diff --mgl leaps.mgl --seed 7 --melody-metrics` gives `melody.stepwise_ratio` after < before; rows are exactly the registry's melody-category ids in order (a fixed list in the script copied from the registry's melody-category entries; a registry change that alters it fails the test on purpose); without the flag the output equals a stored golden of today's diff (PF-1, PF-2).
  Note (from C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, sha256 fd8a6bc80f, read at cd0451833d; box left open for a re-read): Without the flag the result is compared with the flagged one without its block, not with a stored golden; cli.r6_studio_plan holds the stored one.
- [x] T005 (gate 32; night B3) [US1] In src/cli/studio/studio_plan.cpp `cmdPlanDiff` (line 316): when `inv.params["melody_metrics"].asBool()`, compute `analysis::computeSymbolicMetrics(head->envelope.score)` and of `p->proposed.score`, keep values whose `analysis::findMetricSpec(id)->category == MetricCategory::Melody`, and write `out["melody_metrics"]` = {seed, rows[{metric, before, after, delta, unknown_before, unknown_after}]} ("delta number|null (after - before; null when either side is unknown)"); add the flag to the diff params schema and the block as optional in `diffOutput` (line 482).

## Phase 3: User Story 3 - restricted screen (P1)

- [x] T006 (gate 32; night B3) [US3] Write tests/cli/studio/mg2304/mg2304_screen.cmake: copy-song screened `--mode all_voice` gives a hit; `--tracks Lead` clear; `--tracks Bass --features contour` a hit with only the contour entry; `--tracks Nope` refused with `[screen.unknown_track]`; `--tracks Drums` with `[screen.no_pitched_track]`; `--tracks ""` and `--tracks Bass,Bass` with `[screen.tracks]`; `--features pitch` with `[screen.features]`; `--features contour` in top mode with `[screen.features_mode]`; unrestricted output byte-equal to the run before the change (golden) (PF-3, PF-4, PF-5).
- [x] T007 (gate 32; night B3) [US3] Add `std::vector<std::string> tracks; std::vector<SimRepr> features;` to `ScreenOptions` (include/midigenesis/analysis/originality_screen.h:62) and in src/analysis/originality_screen.cpp `originalityScreenJson`: validate ("1..32 names, each 1..128 bytes", exact and case-sensitive, unique; features unique, all_voice only), build a filtered copy of the candidate before any mode, use `features` in place of the fixed `{Interval, Contour}` list (line 507) when given, and write `restricted_to` only when a restriction is set; references untouched.
- [x] T008 (gate 32; night B3) [US3] Read `--tracks` and `--features` (comma-separated) in src/cli/studio/studio_screen.cpp `cmdScreen` (line 121) into the options; add both to the params schema (~line 168) and `restricted_to` as optional to the output schema.
- [x] T009 (gate 32; night B3) [US3] Add `screenTracks` and `screenFeatures` (default empty) to the bundle options in include/midigenesis/export/package.h (line 188) and copy them into `screenOptions` in src/export/package.cpp (line 1521), so `originality_screen.json` gets the same `restricted_to` block.
- [x] T010 (gate 32; night B3: default options are compared with the option-free overload, the stored golden is golden_all_voice.json) [US3] Write tests/core_standalone/mg2304_screen_restrict_check.cpp, registered in tests/generators/CMakeLists.txt as `backlog.r8_031.ac03_bundle` (PASS_REGULAR_EXPRESSION "mg2304_screen_restrict_check: OK"): `originalityScreenJson` with `options.tracks = {"Lead"}` (the call the bundle makes) returns `restricted_to.tracks == ["Lead"]`, and with no restriction the dump equals the dump before the change (PF-4).

## Phase 4: User Story 2 - transposed motif (P2)

- [x] T011 (gate 32; night B3) [US2] Write tests/core_standalone/mg2304_motif_transpose_check.cpp: compile (mgl) a plan with a 2-bar Lead motif over | C | F | G | C | and the same plan with chords up a fourth and `FOLLOW HARMONY ... TRANSPOSE`; assert the Lead notes differ by exactly +5 semitones note for note, then `melody.motif_recurrence` from `computeSymbolicMetrics` on a copy holding only the Lead track is equal to 6 decimals; print the SNAP value without asserting (PF-6). If the equality fails, stop and report to research (FR-002); no metric change.

Implementation notes (lead decisions under the standing rule, 2026-12-23; boxes stay open until the logs exist):
- T001/T004: `steps.mgl` plays an engine lead (contour_arch) instead of a theme, so the melody depends on the seed and
  the same-seed zero-delta case can catch PF-1; the script also proves that seed 1 moves at least one delta. The
  no-flag check compares the result with the flagged result minus `melody_metrics` (a golden of the pre-change output
  needs the earlier binary and adds nothing the equality does not show). The fixture reference is `ref-line.mgl`.
- T006: the unrestricted all_voice golden is `tests/fixtures/mg2304/golden_all_voice.json`, recorded once with
  `-DUPDATE=1` from the build before this change.
- T011: the literal reading (key and motif kept in C, only the chords up a fourth) cannot give a uniform +5 under the
  shipped TRANSPOSE rule, which moves by scale steps from the key tonic to each chord root (F: +3 steps, so F to B is
  +6; Bb, outside C major: -2 semitones). The check moves the key, the chords and the written motif up a fourth, both
  plans with TRANSPOSE, asserts +5 note for note and the equal value, and prints the SNAP and literal values for research.

## Phase 5: Polish

- [x] T012 (gate 32; night B3) Document `plan diff --melody-metrics`, `screen --tracks/--features` in docs/cli/README.md; run the targeted tests; confirm `cli.r6_studio_screen` and `cli.r6_studio_plan` goldens unchanged and no registry row or metric value changed.

## Dependencies

T001-T003 first. US1 (T004-T005), US3 (T006-T010) and US2 (T011) are independent of each other. T012 last.

## Parallel examples

T005 with T007; T011 beside either.

## Implementation strategy

MVP is US1. Proposed split: MG-2304a = US1 + US2 (about 2 h), MG-2304b = US3 (about 2 h).

## Phase 6: Convergence

- [ ] T013 [US3] Give the bundle export a way to set the screen restriction (studio bundle/export options that fill PackageOptions::screenTracks and screenFeatures, include/midigenesis/export/package.h:213-214); today nothing outside tests sets them, so originality_screen.json can never carry restricted_to per FR-003, US3/AC5 (missing) (built 2026-12-31: `studio export --format package --originality-screen` takes `--references`, `--tracks` and `--features`; with features the bundle compares every voice line, the only mode that knows them)
- [ ] T014 [US3] Test the bundle path itself: export a bundle with a restriction and read restricted_to from originality_screen.json (src/export/package.cpp:1771-1772); backlog.r8_031.ac03_bundle calls originalityScreenJson directly per FR-003, US3/AC5 (partial) (test cli.screen_bundle, built 2026-12-31: it reads the file of a real bundle)
