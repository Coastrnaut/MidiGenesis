# Tasks: `studio mgl ablate` and `studio plan set` (MG-918)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/plan-rewrite-cli.md, quickstart.md
**Tests**: required by the ledger acceptance (core.r7_mgl_ablate, cli.r7_mgl_ablate, core.r7_plan_set, cli.r7_plan_set).
Draft code already in the working tree covers T002 (uncommitted at task generation).

## Phase 1: Setup

- [x] T001 Pick the development plans (tests/fixtures/mgl/compile/reference.mgl, harmony/mixed_meter.mgl, harmony/pickup_compound.mgl, arrangement/five_minute.mgl, format/extended.canonical.mgl; none in a registered set) and write synthetic plans in tests/fixtures/r7/plan/ (THEME clauses inside IN blocks, FOLLOW HARMONY, REGISTER, a drums_ track, PARAM velocity, DENSITY before and after IN, ramp ENERGY, no SECTION, CRLF line breaks, non-ASCII comment) and planted variants of one development plan (THEME removed, REGISTER removed, a 0-bar section, a non-number ENERGY) for the not_applicable and error cases (FR-002, FR-010)

## Phase 2: Foundational

- [x] T002 Plan rewrites in include/midigenesis/mgl/plan_rewrite.h and src/mgl/plan_rewrite.cpp: splitLines (str.splitlines), statements, clauses, track, planSections, ablate (full, flat with `:.2f` energy, looped with half-to-even round, no-theme keeping FOLLOW HARMONY, no-register; errors mgl.ablate.energy, mgl.ablate.zero_bars), planSet (set_section_item, first_item, DENSITY and PARAM velocity patterns, `:g` values, optional energy, optional section, probe lines E03_SWING / E03_DRUMS only with probe)

## Phase 3: User Story 1 - ablated plans (P1)

- [x] T003 [US1] `mgl ablate` handler and catalog row in src/cli/studio_music_inputs.cpp (status ablated|not_applicable, no file when not applicable, UTF-8 check exit 4, value of each contract key)
- [x] T004 [P] [US1] core.r7_mgl_ablate in tests/r7/plan/plan_check.cpp: every D/S/P plan x five kinds equals the pinned E02 texts and statuses (tests/fixtures/r7/plan/expected/oracle.json); FOLLOW HARMONY kept; errors; registered in tests/core/CMakeLists.txt

## Phase 4: User Story 2 - parameter edits (P1)

- [x] T005 [US2] `plan set` handler and catalog row in src/cli/studio_music_inputs.cpp (ranges 0..1, velocity 0..2, energy 0..1 exit 2; changed lines; probe_track)
- [x] T006 [P] [US2] core.r7_plan_set in tests/r7/plan/plan_check.cpp: every D/S/P plan x five params x 11 levels (and the CROSS energies 0, 0.5, 1 with tension) equals the pinned edit_plan text with --probe and the probe flag; without probe the probe line is absent; --section edits only that section; formatG cases

## Phase 5: User Story 3 - catalog and CLI (P2)

- [x] T007 [US3] cli.r7_mgl_ablate and cli.r7_plan_set in tests/r7/plan/plan_cli.cmake on both hosts: outputs equal the pinned oracle sha256, failure exits (2, 3, 4, 5, 7), dry run writes nothing, repeat run byte-identical, no absolute path, the real-output fixtures regenerated and compared and the condition-9 key-presence check; registered in tests/cli/CMakeLists.txt

## Phase 6: Polish and cross-cutting

- [x] T008 Run the Python oracle once (scratch script importing the unchanged e02/e03 analysis.py) on the T001 plans; commit tests/fixtures/r7/plan/expected/oracle.json; record script, inputs by class, verdicts and the path-map row proposals in specs/918-mg-918-studio-mgl-ablate/equivalence.md
- [x] T009 Capture the real CLI outputs (both commands, development plans) into tests/fixtures/r7/plan/real/ with a manifest
- [x] T010 Regenerate the command catalog, studio action audit and the studio.py client api block (`cmake -DCLASS=catalogs -P cmake/goldens_update.cmake`)
- [ ] T011 Release build and `ctest -R "^(core\.r7_mgl_ablate|cli\.r7_mgl_ablate|core\.r7_plan_set|cli\.r7_plan_set)$"` through the build token
- [ ] T012 Group merge of main and full Release ctest (with MG-917 and MG-919); confirm `git diff main -- scripts/experiments` touches only the generated studio.py api block (FR-012)

## Dependencies

T002 before T003/T005; T001 before T004/T006/T008; T008 before T004/T006/T007; T003/T005 before T007/T009; all before
T010-T012. US1 and US2 are independent after Phase 2.

## Implementation strategy

MVP: US1 (ablate, the E02 arms). Then US2 (plan set) and the catalog/CLI story.

## Analysis (2026-12-07)

Coverage: FR-001..012 and SC-001..005 each map to at least one task (FR-001/004/005 T002+T004, FR-002/003 T003+T004+T007,
FR-006..008 T005+T006, FR-009 T003+T005+T007+T010, FR-010 T001+T008, FR-011 T007+T009, FR-012 T012; SC-005 T007).
Findings fixed in place: planted inputs (P) were missing from T001/T004/T006 (medium). No constitution conflict, no
ambiguity left, no duplicate requirement.

## Phase 7: Convergence

- [x] T013 State in specs/918-mg-918-studio-mgl-ablate/spec.md FR-012 that the only change under scripts/experiments is the generated client api block of studio.py (written by goldens_update CLASS=catalogs, as plan.md and T010 require), so T012 checks that `git diff main -- scripts/experiments` touches only that block per FR-012 (contradicts)
