# Tasks: E39 specification curve over the final confirmatory primaries (MG-822)

**Input**: specs/822-mg-822-e39-specification-curve-over-the-final-confirmat/ (spec, plan, research, data-model,
contracts/e39-result.md, quickstart)

**Tests**: requested, test-first (research.r6_e39).

**Hold**: specify..analyze only in this group. Phases 1-4 may be pre-built later on planted tables (schedule rule 1);
Phase 5 (run of record) waits for MG-769 and every listed primary, and T016 stays unticked until then.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [x] T001 Freeze check: confirm E39's entry sha256 `f0dd08789f28f9350955dab5a405007ccb6503eadbed53e0bbffad6fbb1b38be` in docs/lab/round6/experiments-r6.md through `freeze.py` and the multiplicity registry hash recorded in scripts/experiments/frozen.json
- [x] T002 Register research.r6_e39 (`python -I tests/r6/e39/test_e39.py`, label research, PASS_REGULAR_EXPRESSION `r6_e39: OK`, TIMEOUT 1800) in tests/r6/experiments.cmake like research.r6_e59; reconfigure; `ctest -N -R "^(research\.r6_e39)"` gives Total Tests: 1
- [x] T003 Write deviations D1 (levels) and D2 (raw tables) into the E39 deviations text in scripts/experiments/e39/analysis.py (DEVIATIONS list, written to deviations.md by the runner before any analysis)

## Phase 2: Foundational

- [x] T004 Add `first_seed` to `aggregation` and `cluster_percentile` to `interval` in MULTIVERSE_DIMENSIONS in scripts/experiments/stats.py (existing options kept), implement them in `analyse_specification`, and add validation cases to stats.py's validate set (D1); run `python -I scripts/experiments/stats.py validate`
- [x] T005 [P] Write planted controls in tests/r6/e39/controls/: a robust raw table (same sign under every specification) and a fragile one where only zero handling flips the sign, each with its `mg.multiverse` declaration

## Phase 3: User Story 1 - Robustness label per primary (P1)

**Independent test**: research.r6_e39 self-check and control dry run.

- [x] T006 [US1] Write the failing cases in tests/r6/e39/test_e39.py: runner self-check; controls labelled robust and fragile (SC-001); a mislabelled control -> `not_estimable` "void" (FR-007); a planted primary with a missing raw table and one with a hash mismatch -> per-primary `not_run` with reason while the others are analysed (US1/AC3); every registry primary appears in `per` or `not_run` (SC-002); no `p_raw` on the primary and frozen outcomes unchanged (SC-003, FR-006)
- [x] T007 [US1] Implement scripts/experiments/e39/analysis.py: read `families[*].members` of scripts/experiments/multiplicity_registry.json (FR-002); for each `ENN.primary` read the source's frozen result and raw table through evidence.py `results_build` and the source manifest hash (FR-003)
- [x] T008 [US1] Build one declaration per primary with exactly E39's levels, the source's frozen level as `preregistered`, non-applicable dimensions skipped and listed (FR-004); call `stats.specification_curve` with seed 20261203 and the 512 sampling limit; write curves/ENN.json and curves/ENN.svg
- [x] T009 [US1] Set the outcome per FR-010 (support: complete census with controls correct; not_estimable: void or nothing analysable); result `family: null`, `moves: []` (data-model)

## Phase 4: User Story 2 - What moves the effect (P2)

- [x] T010 [US2] Add the failing case: the planted fragile table names `zeros` as the most influential dimension; a skipped dimension is listed (US2/AC1, AC2)
- [x] T011 [US2] Report per primary `significant_share`, `median_effect`, `effect_range`, `most_influential_dimension` and outcome-label changes across specifications in result.json and result.md (FR-005)
- [x] T012 [US2] Run research.r6_e39 on planted data only; `r6_e39: OK`

## Phase 5: Run of record (HELD: after MG-769 and every listed primary)

Held 2026-12-06 (pre-build): T013-T016 stay open until MG-769 passes and every listed primary has its registered run
with a raw table listed in its manifest (`raw_tables`, deviation D2; no source writes one yet, so today every primary
would be `not_run` in E39). The analysis, controls and test are pre-built on planted tables.

- [ ] T013 Confirm every listed primary has a recorded registered run on the R6-230 evidence build (ledger) and the evidence build exists under out/r6-evidence/<commit>
- [ ] T014 Run `python -I scripts/experiments/run_experiment.py E39 --bin-root <main>/out/r6-evidence/<commit>` from a clean tree (FR-008)
- [ ] T015 Check results/E-39/ (manifest fields of FR-008, curves/, result.md) and extend test_e39.py's result check to the recorded result
- [ ] T016 Commit docs/lab/engineering/rounds/round6/results/E-39/ and regenerate the results registry (`evidence.py results write`)

## Phase 6: Polish

- [x] T017 [P] Add the E39 row to scripts/experiments/README.md
- [ ] T018 Run `ctest --preset agent-ninja-release -R "^(research\.r6_e39|governance\.|docs\.)"` through the build token; confirm no network, provider or product binary run (FR-009)

## Dependencies

- Phase 1 -> Phase 2 -> US1 -> US2 -> Phase 5 (held) -> Phase 6. T005 can run beside T004.

## Implementation strategy

Pre-build Phases 1-4 on planted tables; record nothing. The run of record is one command once every primary has run.

## Phase 7: Convergence

- [x] T019 Record deviations D3 (Holm-adjusted p shown read-only in frozen-beside.json, not result.json), D4 (validated fixed seeds) and D5 (primary estimate = median same-sign share, MDE not applicable) in plan.md Deviations and the data-model Primary/Result per plan: Deviations (partial)
