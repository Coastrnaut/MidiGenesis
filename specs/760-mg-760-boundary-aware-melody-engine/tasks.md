# Tasks: Boundary-aware melody engine (MG-760)

**Input**: spec.md, plan.md, data-model.md, contracts/engine-mode.md, research.md, quickstart.md
**Tests**: required (test-first): `core.r6_boundary_melody`, `governance.r6_boundary_engine_heldout`, `cli.r6_engine_mode_flag`
**Pipelined**: implement starts only after MG-756 is on main (or the lead reports it done) and is merged into this branch.

## Phase 1: Setup

- [X] T001 Merge main (with MG-756) into feat/mg-739-760-diag-boundary and resolve in one commit; read include/midigenesis/analysis/seam_metrics.h and the MG-753 cadence checker names in include/midigenesis/theory/ to fix the held-out list
- [X] T002 Planted songs in tests/r6/boundary_melody/songs/: two_sections.mgl, cadence_end.mgl, narrow_register.mgl, theme_lead.mgl (plan §Fixtures)

## Phase 2: Foundational

- [X] T003 `enum class EngineMode { Default, BoundaryAware }`, `engineModeName`, `engineModeFromName` and the `applyBoundaryClose` declaration in include/midigenesis/generators/math.h; `CompileOptions::engineMode` (default `Default`) in include/midigenesis/mgl/compiler.h

## Phase 3: User Story 1 - Lead lines close at section ends (P1)

**Independent test**: core.r6_boundary_melody

- [X] T004 [US1] Write tests/r6/boundary_melody/boundary_melody_check.cpp and register it as `core.r6_boundary_melody` in tests/core/CMakeLists.txt (fails before T005/T006): closing pc and held end on the planted songs, seeds 1-3 (US1-1); cadence-target closing (US1-2); rerun byte-identical (US1-3); default and no-option compile byte-identical on the 24 R6-004 songs and the planted songs (US1-4); narrow register and THEME lead unchanged, compile ok, no new diagnostic (US1-5); every non-lead track byte-identical to default (US1-6); direct unit cases of `applyBoundaryClose` (no notes, tie rule, duplicate collision)
- [X] T005 [US1] Implement `gen::applyBoundaryClose` in src/generators/melody.cpp per plan §Design 2 (no random draws, nothing but the last note touched)
- [X] T006 [US1] Call the step in src/mgl/compiler.cpp after the cadence loop for `TrackRole::Lead` ENGINE cells when `options.engineMode == BoundaryAware`

## Phase 4: User Story 2 - The mode is a visible, opt-in flag (P1)

**Independent test**: cli.r6_engine_mode_flag

- [X] T007 [US2] Write tests/r6/boundary_melody/engine_mode_flag.cmake and register `cli.r6_engine_mode_flag` in tests/cli/CMakeLists.txt (fails before T008/T009): compile with boundary-aware differs and exits 0 (US2-1); default flag equals no flag (US2-2); `--engine-mode loud` exits 2 naming both values on both commands (US2-3); `studio reproduce --mgl --seed --engine-mode boundary-aware --json` via midigenesis_studio_core reports `engine_mode` and its `smf_sha256` equals the sha256 of the compile output file (US2-4)
- [X] T008 [US2] `--engine-mode` on `midigenesis mgl compile` in src/cli/mgl_cli.cpp (usage text lists `default|boundary-aware`)
- [X] T009 [US2] `engine_mode` param and JSON output field (enum default|boundary-aware, always present) in src/cli/studio_reproduce.cpp, `studio.usage.engine_mode` exit 2; regenerate the command catalog, the studio action audit and the count markers

## Phase 5: User Story 3 - The engine never reads the measures that judge it (P1)

**Independent test**: governance.r6_boundary_engine_heldout

- [X] T010 [US3] Write tests/r6/boundary_melody/heldout_check.cmake and register `governance.r6_boundary_engine_heldout` (scan of src/generators/** and include/midigenesis/generators/** for the held-out header and function list (US3-1); `MODE=selftest` planted text in the build tree must be reported with file and function (US3-2); every listed function declared in include/** or src/analysis/*.h (US3-3))

## Phase 6: Polish & evidence

- [X] T011 Pins: classes for new test files in tests/fixtures/pins-manifest.json if any 64-hex literal is added; `cmake -DCLASS=pins -DREASON=... -P cmake/goldens_update.cmake`; honesty entry in tests/r6/end_user_paths/honesty-reasons.json only if a PASS_REGULAR_EXPRESSION test is added
- [X] T012 Reconfigure, build agent-ninja-release; count check `ctest -N -R "^(core\.r6_boundary_melody|governance\.r6_boundary_engine_heldout|cli\.r6_engine_mode_flag)$"` lists 3; run them; regression suites (`-R "^(core\.r6_|regression\.|core\.mgl)"`) stay green
- [X] T013 Evidence under .autonomy/evidence/MG-760/ (command, exit code, log sha256, revision); checklist count 0; final report

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006; T007 after T003 → T008 → T009; T010 after T001; T011-T013 last.

## Parallel examples

T004, T007 and T010 are separate files and can be written together after T003.

## Implementation strategy

MVP = US1 (the step and its core test); then the flag (US2) and the held-out guard (US3).

## Phase 7: MG-756 red-team follow-up (findings M1, M2, 2026-12-06)

- [X] T014 Widen tests/r6/boundary_melody/heldout_check.cmake to the M1 held-out set. It covers the cadence checkers and checkers_harmony.h, the registry entry points, `"seam.` filters, the key estimator, tier B engine-path sources (compiler, replay, mgl compile, studio reproduce) and one self-test per pattern. Record FR-011 in spec.md: the closing seam metrics are true by construction for this arm and are never evidence.
