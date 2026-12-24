# Tasks: Motif continuity, constraint conflict and fair two-arm comparison (MG-1062)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/regen-context-motif.md, quickstart.md
**Tests**: requested by the acceptance ids (independent motif check, typed refusal with hash, kit run).

## Phase 1: Setup

- [X] T001 Register `motif_continuity_check` (core runner, `core.motif_continuity`) in `tests/regen_scope.cmake` and add
  `src/generators/motif_context.cpp` to the generator sources if they are listed (else globbed)

## Phase 2: Foundational

- [X] T002 Add `motif`, `registerLow`, `registerHigh` to `RegenSpec` and `motifPlaced`, `motifUnavailable`,
  `motifOctaveShift`, `registerFolded`, `leftOutRegister` to `RegenReport` in `include/midigenesis/generators/edit.h`;
  validation in `src/generators/edit.cpp` (`regen.context_required`, `regen.bad_register`, "0 <= low <= high <= 127")

## Phase 3: US1 Motif continuity (P1)

- [X] T003 [US1] Write `include/midigenesis/generators/motif_context.h` and `src/generators/motif_context.cpp`: hook from
  the before window, placement (FR-003), drum rhythm-only, unavailable reasons
- [X] T004 [US1] Call the motif step in the context arm of `regenerateRegion` after `applyContext` in `src/generators/edit.cpp`
- [X] T005 [US1] Write the independent motif oracle and US1 cases (placed relation, changed pitch, planted altered result,
  no hook) in `tests/core_standalone/motif_continuity_check.cpp`

## Phase 4: US2 Constraint conflict (P1)

- [X] T006 [US2] Register step in `src/generators/motif_context.cpp`: whole-motif octave shift, fold of other notes,
  final-beat chord check, `regen.context_conflict` messages
- [X] T007 [US2] US2 cases (narrow register, chord conflict, octave shift, context_required, bad_register; event hash
  and locks unchanged on refusal) in `tests/core_standalone/motif_continuity_check.cpp`

## Phase 5: US4 Variant context mode (P3)

- [X] T008 [US4] `NativeVariantOptions` and `nativeVariantGenerator(options)` in
  `include/midigenesis/orchestration/variant_jobs.h` and `src/orchestration/variants/variant_jobs.cpp` (default = basic)
- [X] T009 [US4] Variant cases (default patch unchanged, context mode places the motif) in
  `tests/core_standalone/motif_continuity_check.cpp`

## Phase 6: US3 Fair two-arm kit comparison (P2)

- [X] T010 [US3] `tools/evidence/kit/ops/regen_arms.cpp` (fixture from the brief seed, `opRegenBasic`, `opRegenContext`),
  rows in `tools/evidence/kit/ops/registry.cpp`, source in `tools/evidence/CMakeLists.txt`
- [X] T011 [US3] `tests/evidence/kit/runs/regen-arms-dev.json`, `tests/evidence/kit/regen_arms.cmake` (paired run,
  planted conflict, listening pair and key), registration `evidence.r8_kit_regen_arms` in `tests/evidence/CMakeLists.txt`
- [X] T012 [US3] Approved operation_versions differences for both rows in `tests/evidence/kit/old_runner/approved.json`

## Phase 7: Polish

- [X] T013 Build through the build token; run `core.motif_continuity`, `core.region_context`, `core.variant_jobs`,
  `evidence.r8_kit_` and `^(governance|docs)\.` through the test token; record in
  `specs/1062-mg-1062-motif-continuity-constraint-conflict-fair/evidence/targeted-tests.md`
- [X] T014 SC-004: MG-1061's context fixtures give the same event hashes (the region context check passes unchanged)

## Dependencies

T002 -> T003/T004 -> T005; T006 after T003; T008 after T004; T010 after T004; T011 after T010. Stories US1, US2 share
`motif_context.cpp`; US3 and US4 are independent of each other.

## Implementation strategy

MVP: US1 + US2 (AC03, AC05). Then US3 (AC06) and US4.

## Phase 8: Convergence

- [X] T015 Keep each fresh note's own pitch on drum tracks in the motif step (rhythm only) in `src/generators/motif_context.cpp` and add a drum case to `tests/core_standalone/motif_continuity_check.cpp` per spec Edge Cases / plan step 3 (contradicts)
- [X] T016 Add a chord-conflict refusal through `regenerateRegion` (hard register with no chord tone near the final-beat note) with an unchanged event hash to `tests/core_standalone/motif_continuity_check.cpp` per SC-002 (partial)

## Phase 9: Convergence

- [X] T017 Register `evidence.r8_kit_regen_arms` again in `tests/evidence/CMakeLists.txt` (the `add_test` of 2ddb610dc, dropped in merges 7108f919b and 3b3b2ae87) and run it, so the paired run and the planted conflict run execute on main per FR-010, SC-003 (missing) - registered as `evidence.kit_regen_arms` (no round wording: the `governance.no_round_wording` ratchet of tests/evidence has no room for three more lines) with its test-audit and core-step dropped-list rows; written, not run: run deferred to the final test run. Run 2026-12-24 in slot-6 at c93af93fd8: evidence.kit_regen_arms Passed (C:/GIT/MidiGenesis-tmp/group-logs/g5/t2.log)
- [X] T018 Count the final-beat retarget of FR-005 in the report (`MotifApplication.retargeted`, `RegenReport.finalBeatRetargeted`; FR-006 allows no relaxation without a report) and check 1 on the move and 0 without it in `tests/core_standalone/motif_continuity_check.cpp` (lead 2026-12-24: the count was not added). Done: the direct case counts 1, the full path counts 0 because MG-1061's context step retargets first; core.motif_continuity Passed at c93af93fd8 (group-logs/g5/t2.log)
