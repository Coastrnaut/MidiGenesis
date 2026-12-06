# Tasks: Boundary-aware transition engine (MG-766)

**Input**: spec.md, plan.md, data-model.md, contracts/boundary-transition.md, research.md, quickstart.md
**Tests**: required (test-first): `core.r6_boundary_transitions`, `cli.r6_engine_mode_transition`, `governance.r6_boundary_transition_heldout`
**Pipelined**: implement starts only after MG-760 and MG-885 are on main and merged into the implementing branch (research C2 merge order); no frozen seam file is edited (FR-012).

## Phase 1: Setup

- [X] T001 Merge main (with MG-760 and MG-885) into the implementing branch and commit the merge at once; confirm `gen::EngineMode`, `CompileOptions::engineMode` and MG-760's `applyBoundaryClose` call in src/mgl/compiler.cpp exist, and that `git diff main -- docs/lab/engineering/rounds/round6/contracts/ src/analysis/ src/theory/checkers_harmony.cpp include/midigenesis/analysis/ include/midigenesis/theory/checkers_harmony.h` is empty (stop and report if the design would need a change there)
- [X] T002 [P] Planted songs in tests/r6/boundary_transitions/songs/: pickup_lead.mgl, drum_fill.mgl, cadence_end.mgl, riser.mgl, mixed_leads.mgl (plan §Fixtures; header comment "written for MidiGenesis tests", original material)

## Phase 2: Foundational

- [X] T003 Declare `applyBoundaryTransition(std::vector<Note>&, const FormCue&, const Context&, Tick cellStart, Tick cellEnd, TrackRole, int low, int high)` and `boundaryTransitionRules()` in include/midigenesis/generators/transition_generation.h (namespace mg::gen::tr; comment cites MG-766/R6-201 and the held-out rule; no new include) with an empty-body stub in src/generators/transition_generation.cpp so the tests compile and fail

## Phase 3: User Story 1 - Transitions lead into the next section (P1)

**Independent test**: core.r6_boundary_transitions

- [X] T004 [US1] Write tests/r6/boundary_transitions/boundary_transitions_check.cpp and register `core.r6_boundary_transitions` (mg_core_tests program, links mg_core only, PASS_REGULAR_EXPRESSION "r6_boundary_transitions_check: OK") in tests/core/CMakeLists.txt; it must fail before T005/T006. Cases: approach tone ending at the boundary in every placeable non-final section of pickup_lead.mgl and riser.mgl, seeds 1-3 (US1-1); arrival root from the declared chord at the boundary, tonic without one, pickup skipped at the cadence boundary of cadence_end.mgl (US1-2); drum_fill.mgl last-bar velocities non-decreasing, never lower than default, onsets and pitches equal default (US1-3); rerun byte-identical (US1-4); default and no-option compiles byte-identical on the 24 tests/fixtures/r6/main/songs/main-NN.mgl and the planted songs, plus a check that no R6-004 song uses a `transition`-category engine and its boundary-aware output equals MG-760's rule output (US1-5); direct unit cases: final section, sectionIndex -1, empty window, register without an approach tone, duplicate collision, tie rules, arrival root outside the scale, and on every planted song the boundary-aware diagnostics list equals the default-mode diagnostics list (no new diagnostic) (US1-6); mixed_leads.mgl: non-lead non-transition tracks equal default, the contour lead meets the MG-760 closing rule, the transition lead has the pickup and not the closing tone (US1-7)
- [X] T005 [US1] Implement `applyBoundaryTransition` in src/generators/transition_generation.cpp per plan §Design 2 (boundary test, one-bar window, fill ramp, pickup with cadence skip, arrival root, approach pitch classes, candidate order, no RNG, no note added or removed, no new include)
- [X] T006 [US1] Hook in src/mgl/compiler.cpp at MG-760's call site after the cadence loop: compute the ran engine's category from `reg.info(out1.origin)`; when boundary-aware and category `transition`, call `gen::tr::applyBoundaryTransition(out1.notes, in.form, ctx, s0, s1, at.role, in.low, in.high)` and skip `applyBoundaryClose`; otherwise MG-760's call is unchanged (FR-007)

## Phase 4: User Story 2 - The same opt-in flag selects the transition mode (P1)

**Independent test**: cli.r6_engine_mode_transition

- [X] T007 [US2] Write tests/r6/boundary_transitions/engine_mode_transition.cmake and register `cli.r6_engine_mode_transition` in tests/cli/CMakeLists.txt (same pattern and Qt PATH environment as `cli.r6_engine_mode_flag`; drives `midigenesis` and `midigenesis_studio_core` on pickup_lead.mgl): boundary-aware exits 0 and the transition track differs from default (US2-1); `--engine-mode default` equals no flag (US2-2); `studio reproduce --mgl --seed 1 --engine-mode boundary-aware --json` reports `engine_mode` "boundary-aware" and its `smf_sha256` equals the sha256 of the compile output (US2-3); `--engine-mode transitions` exits 2 naming both values on both commands (US2-4). Fails before T006 (US2-1)

## Phase 5: User Story 3 - The transition engine never reads the measures that judge it (P1)

**Independent test**: governance.r6_boundary_transition_heldout (scan) and core.r6_boundary_transitions (rule set)

- [X] T008 [P] [US3] Write tests/r6/boundary_transitions/heldout_check.cmake and register `governance.r6_boundary_transition_heldout` in tests/governance/CMakeLists.txt (`-DROOT -DWORK`, LABELS governance, TIMEOUT 120): tier A and tier B scans with the plan §Design 4 list and the tier A include isolation (US3-1); one planted scratch file per pattern under WORK must be reported with file and pattern, a clean planted file must pass (US3-2); every listed function declared in include/** or src/analysis/*.h, every tier file exists (US3-3); exit code decides
- [X] T009 [US3] In tests/r6/boundary_transitions/boundary_transitions_check.cpp add the rule-set case: `boundaryTransitionRules()` equals the three ids, none starts with `seam.`, `orch::objectiveGuardOverlap(rules, orch::e29HeldOutGuardIds())` is empty, and a planted rule set with `seam.pitch_jump` yields that id (US3-4)
- [X] T010 [US3] Implement `boundaryTransitionRules()` in src/generators/transition_generation.cpp (`transition.pickup_approach`, `transition.pickup_end`, `transition.fill_ramp`)

## Phase 6: Polish & evidence

- [X] T011 Pins and honesty: classes in tests/fixtures/pins-manifest.json for any new 64-hex literal (`cmake -DCLASS=pins -DREASON=... -P cmake/goldens_update.cmake`); honesty entry in tests/r6/end_user_paths/honesty-reasons.json for the PASS_REGULAR_EXPRESSION test if that check requires it (done: pins rule not needed, no 64-hex literal in MG-766 files; honesty covered by the existing mg_core_tests runner entry and the cmake -P script entry)
- [X] T012 Reconfigure and build agent-ninja-release (build token, below normal, -j 8); count check `ctest -N -R "^(core\.r6_boundary_transitions|cli\.r6_engine_mode_transition|governance\.r6_boundary_transition_heldout)$"` lists 3 (the ledger regex lists 2); run them; regression guard `-R "^(core\.r6_boundary_melody|governance\.r6_boundary_engine_heldout|governance\.r6_seam_contract_frozen|core\.mgl|regression\.)"` stays green; full Release ctest after the final merge of main (done: targeted 6/6 and regression guard green; full Release ctest after the final merge of main 6547fe969: 1637/1637 in two parts, .autonomy/evidence/MG-766/slot8-full-suite.txt)
- [X] T013 Evidence under .autonomy/evidence/MG-766/ (command, exit code, log sha256, revision for test-core, test-cli, test-heldout); `grep -c "\- \[ \]" specs/766-mg-766-boundary-aware-transition-engine/checklists/*.md` is 0; final report naming the by_construction labels for research's E17 deviation log and the R6-004 no-transition-engine note (done: .autonomy/evidence/MG-766/slot8-targeted-ctest.txt, 6/6 at 347409276; checklists build 25/25, requirements 16/16)

## Dependencies

T001 → T002, T003 → T004 → T005 → T006; T007 after T003 (fails until T006); T008 after T001 (independent of T003-T006); T009 after T004 → T010; T011-T013 last.

## Parallel examples

T002 and T008 touch separate files and can run together after T001; T004, T007 and T008 are separate test files and can be written together after T003.

## Implementation strategy

MVP = US1 (the step, the hook and its core test); then the flag test (US2) and the held-out guard and rule set (US3). One commit per phase.
