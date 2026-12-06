# Tasks: E50 diagnostic information and fix effectiveness (MG-806, pre-build)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/e50-result.md
**Tests**: research.r6_e50 (named in the R6-175 prompt; test-first).

## Phase 1: Setup

- [X] T001 Freeze check: `python -I scripts/experiments/freeze.py --check` passes with E50's entry sha256 ebefe73b...628d35 unchanged
- [X] T002 Allow tests/r6/e50/ in tools/repo_check/checks/no_python_tooling.cpp (Permanent, "tests of the E50 analysis in scripts/experiments/") and add test_e50.py to the experiment-tests reason in tests/r6/end_user_paths/honesty-reasons.json

## Phase 2: Tests first (US1, US2, US3)

- [X] T003 [US1] Write tests/r6/e50/test_e50.py: simulated studio CLI (catalog, `mgl diagnostics --list/--explain` over 30 planted codes with plan examples, `mgl validate --fixes` replying the seeded code first, `mgl repair --info A..D` with planted per-arm outcomes); all-or-nothing C vs B -> estimate 1.0, interval [1, 1], p_raw < 0.05, support; identical arms -> estimate 0, null; C below B -> contrary naming codes; 24 codes -> not_estimable
- [X] T004 [US2] Add to tests/r6/e50/test_e50.py: D-C and B-A secondaries with ids and raw p, McNemar description, new-error rate from planted `worse`, collateral proxy (reply sha256 equal to the fix-applied text), no adjusted or unkeyed p in the result (runner validate)
- [X] T005 [US3] Add to tests/r6/e50/test_e50.py: an item whose validate reports another first code is dropped and counted; a non-plan example code is listed as not seedable; mined codes from tests/r6/mgl/taxonomy/taxonomy.json are marked; an excluded repair call leaves the pairing; fallback_active switches to the sign test; repairer pin and item-set sha256 present; no network or process imports
- [X] T006 Register CTest research.r6_e50 in tests/r6/experiments.cmake (PASS_REGULAR_EXPRESSION "r6_e50: OK", TIMEOUT 600)

## Phase 3: Implementation

- [X] T007 [US3] scripts/experiments/e50/analysis.py: catalog check, registry read, item procedure (example + 24 song re-seeds, keep rule), items/ and items.json, repairer pin, item-set hash, mined marks
- [X] T008 [US1] scripts/experiments/e50/analysis.py: four repair calls per item, exclusions, code-level C-B with stats.cluster_mean_t (p_greater) and stats.cluster_bootstrap_ci, sign-test fallback, outcome mapping, per-code.json
- [X] T009 [US2] scripts/experiments/e50/analysis.py: secondaries list (D-C, B-A, McNemar per step), by-arm/stage/code success, new-error rate, collateral proxy, DEVIATIONS
- [X] T010 [US1] Bounded dry run of the real entry with the slot binaries in tests/r6/e50/test_e50.py (codes limited by text replacement, two songs; never of record; skip line without midigenesis_ws)

## Phase 4: Verification

- [ ] T011 Build Release through the build token and run `ctest --preset agent-ninja-release -R "^(research\.r6_e50|governance\.r6_no_python_tooling|governance\.r6_test_honesty)$"`
- [ ] T012 [US4] RUN OF RECORD (OPEN, pre-build): after MG-769 passes, run `python -I scripts/experiments/run_experiment.py E50 --bin-root <evidence build>` from a clean tree and commit docs/lab/engineering/rounds/round6/results/E-50/ (result.md, manifest.json, per-code.json)

## Dependencies

T001-T002 -> T003-T006 -> T007-T009 -> T010 -> T011. T012 waits on MG-769.

## Implementation strategy

US3 (item set) and US1 (primary) first; US2 extends the same analysis; the run of record is the only open task.
