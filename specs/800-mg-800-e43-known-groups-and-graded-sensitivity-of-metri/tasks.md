# Tasks: E43 known-groups and graded sensitivity of metrics to their constructs

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/e43-result.md. Tests are requested (named test `research.r6_e43`).

## Phase 1: Setup

- [X] T001 Freeze check: E43 entry sha256 `d6e6958e…7307a5` in scripts/experiments/frozen.json; E43.primary key (family C13-R1, fallback sign_test) in scripts/experiments/multiplicity_registry.json; registry entry in scripts/experiments/evidence_registry.json; MG-717 manifest sha256 equals tests/r6/metamorphic/levels/frozen.json

## Phase 2: User Story 1 - Aggregate sensitivity on holdout songs (P1)

**Independent test**: `research.r6_e43`.

- [X] T002 [US1] Write research.r6_e43 test-first in tests/r6/e43/test_e43.py: a simulated studio CLI answering `validity levels` with planted per-level values (declared metrics responding as declared, a non-responding variant, a crash) over a synthetic stand-in holdout folder of 12 songs and the 24 main songs; primary song values, one-sided Wilcoxon p, Hodges-Lehmann shift equal hand values; support / null / contrary; sealed holdout (holdout verify not `verified`) -> not_estimable with zero studio calls; a control metric made to hold -> not_estimable (void); fallback sign test; no process/socket import; register in tests/r6/experiments.cmake, tests/r6/end_user_paths/honesty-reasons.json and the no_python_tooling allow-list if needed
- [X] T003 [US1] Implement scripts/experiments/e43/analysis.py: CONSTRUCT_MAP, holdout parameter and verify gate, levels calls per (song, seed), seed means, signed rho (nan -> 0), song values, primary (wilcoxon or sign test, hodges_lehmann, MDE), controls and the void rule, outcome per FR-005, songs.json

## Phase 3: User Story 2 - Per-metric verdicts and known groups (P2)

- [X] T004 [US2] Extend tests/r6/e43/test_e43.py: per-metric rows (verdict holds/fails/undetermined, permutation p, BH p, AUC, Cliff's delta, violations, dead zones, leakage) for both strata; M level set equal to a planted manifest -> M rows; one differing hash -> M `not_estimable: level_set_mismatch` with the primary unchanged; H manifest written with its sha256; H-M agreement; RT-C15-2/RT-C16-1 not_estimable rows
- [X] T005 [US2] Implement the per-metric rows, the M freeze check against tests/r6/metamorphic/levels/manifest.json, the H manifest (levels-manifest-h.json), agreement and metrics.json in scripts/experiments/e43/analysis.py
- [X] T006 [US2] Bounded dry run of the real E43 entry in tests/r6/e43/test_e43.py: planted root with a synthetic stand-in holdout (two main-set songs copied under stand-in names, MG-776 unseal layout, verified), analysis bounded to two songs per stratum, two constructs and one seed, slot binaries; outcome recorded, mode dry; skip line plus OK without midigenesis_ws.exe

## Phase 4: Polish

- [X] T007 Add the E43 row to scripts/experiments/README.md
- [X] T008 Run `ctest -R "^research\.r6_e43$"` through the build token; fix until green (done: full Release ctest on e5a1977ea after merging main 6547fe969: 1641 of 1643 passed, every feature test and every governance and docs test among them; test_professional_mode and research.r6_e15 failed outside this group and are rerun alone)
- [X] T009 Test-count check `ctest -N -R "^(research\.r6_e43)$"` gives 1; full Release ctest after merging main (done: full Release ctest on e5a1977ea after merging main 6547fe969: 1641 of 1643 passed, every feature test and every governance and docs test among them; test_professional_mode and research.r6_e15 failed outside this group and are rerun alone)
- [ ] T010 RUN OF RECORD (open until MG-769 and the MG-776 unseal; outside ctest): `python -I scripts/experiments/run_experiment.py E43 --bin-root <main>/out/r6-evidence/<commit>` from a clean tree; result.md, songs.json, metrics.json, levels-manifest-h.json, deviations.md, manifest under docs/lab/engineering/rounds/round6/results/E-43/

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007..T009; T010 waits on MG-769 and MG-776.

## Implementation strategy

MVP = US1 (the primary and the holdout gate); US2 adds the secondaries and the freeze check in the same files.
