# Tasks: Power and MDE calculator in the one stats package (MG-705, R6-121)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/stats-power.md, quickstart.md
**Named test (test-first)**: `governance.r6_stats_power`

## Phase 1: Setup

- [X] T001 Create tests/r6/stats/ and add the reference generator tests/r6/stats/power_reference.py (independent code paths: binomial/trinomial enumeration, quadratic Wilson, Simpson TOST and design analysis, 2^n Wilcoxon critical values plus a simulation seeded 20261204; Newcombe 1998 Table I case with tolerance 0.0001)
- [X] T002 Generate tests/r6/stats/power_reference.json with `python -I tests/r6/stats/power_reference.py --write` (schema midigenesis.r6.power_reference.v1)

## Phase 2: Foundational (test first)

- [X] T003 Write tests/r6/stats/test_power.py: reference agreement (exact within 0.01 or the case tolerance, simulated within three combined MC SEs), byte-identical regeneration, one definition per package test under scripts/experiments/, power section calls the package tests and never the global random, CLI on temporary entries, freeze outcomes 0/7/0/7 (sized, underpowered, labelled with half-width, labelled without half-width), `--evidence FILE` (schema midigenesis.r6.power_selftest.v1), prints `r6_stats_power: OK`
- [X] T004 Register governance.r6_stats_power in tests/governance/CMakeLists.txt (Python3 `-I`, `--evidence` to .autonomy/evidence/MG-705/power-selftest.json, LABELS governance, PASS_REGULAR_EXPRESSION `r6_stats_power: OK`, TIMEOUT 900) and reconfigure; confirm the test fails before T005

## Phase 3: User Story 2 - Trust the power numbers (P1)

**Independent test**: the reference cases of test_power.py pass.

- [X] T005 [US2] Append the power section (`# Power and minimum detectable effect`) to scripts/experiments/stats.py: design_effect, effective_n, _wilcoxon_critical, power_wilcoxon, power_sign, power_mcnemar, wilson_halfwidth, newcombe_halfwidth, spearman_halfwidth, power_tost, retrodesign, n_for_power, mde (seed 20261203, 10,000 replications, explicit random.Random)

## Phase 4: User Story 1 - Size an entry before the run (P1)

**Independent test**: `python -I scripts/experiments/stats.py E90 --root <tmp> --json` prints power, MC SE, n for 0.8 and MDE.

- [X] T006 [US1] Add size_entry (kinds census, precision-only, wilcoxon_signed_rank, sign, mcnemar_exact, not_sized; defaults alpha 0.05, ICC 0.3) and the `stats.py E-NN [--root DIR] [--json]` entry point (explicit sys.path insert of scripts/experiments/) in scripts/experiments/stats.py

## Phase 5: User Story 3 - Refuse an underpowered freeze (P1)

**Independent test**: freeze --write on a temporary underpowered entry exits 7 and names the precision-only label.

- [X] T007 [US3] Add freeze_problem to scripts/experiments/stats.py and call it from write() in scripts/experiments/freeze.py for entries being frozen for the first time (EXIT_REFUSED, nothing written)

## Phase 6: Polish

- [X] T008 [P] Document the power section and the freeze gate in scripts/experiments/README.md
- [X] T009 Run governance.r6_stats_power, governance.r6_stats_parity, the r6_runner tests and the `^governance\.` / `^docs\.` groups; count check `ctest -N -R r6_stats_power` gives Total Tests: 1
- [X] T010 Write the evidence to .autonomy/evidence/MG-705/ (selftest JSON, ctest log, count)

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008..T010. US2 is the base of US1 and US3 (same file, sequential).

## Parallel opportunities

T008 can run beside T009. Everything else touches stats.py or depends on it.

## Implementation strategy

MVP: US2 (correct power figures). Then US1 (entry sizing) and US3 (freeze gate).

## Phase 7: Convergence

- [X] T011 Print an explicit freeze verdict line (`freeze: ok` or the refusal) in the text output of scripts/experiments/stats.py E-NN per FR-004 (partial)
