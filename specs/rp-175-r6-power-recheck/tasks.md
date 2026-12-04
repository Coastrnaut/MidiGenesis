# Tasks: Round 6 power recheck (RP-175)

**Input**: specs/rp-175-r6-power-recheck/ (spec.md, plan.md, research.md, data-model.md, contracts/output-schema.md)

## Phase 1: Setup

- [X] T001 Read the 18 contrast and 3 reanalysis entries of docs/lab/round6/experiments-r6.md and the X1-X8 baselines in docs/lab/paper/experiments.md and docs/lab/paper/exp/x8-results.md (read-only)

## Phase 2: Foundational

- [X] T002 Implement exact helpers (binomial tail, signed-rank null distribution, exact McNemar power, t CDF via incomplete beta, normal quantile) in docs/lab/round6/tools/power_recheck.py
- [X] T003 Implement the index coverage check (exit 1 on missing or extra contrast/reanalysis ids) in docs/lab/round6/tools/power_recheck.py

## Phase 3: User Story 1 - power per entry (P1)

**Independent test**: output lists 21 entries with power or MDE at alpha/m_family and alpha/m_round.

- [X] T004 [US1] Encode each entry's EntryRow (n, test, alpha, sided, effect, source, m_family) in docs/lab/round6/tools/power_recheck.py
- [X] T005 [US1] Compute signed-rank and cluster-t power by fixed-seed simulation (seed 20261203) for E02, E17, E29, E31, E43, E47, E04, E32, E50, E52 in docs/lab/round6/tools/power_recheck.py
- [X] T006 [US1] Compute exact binomial and McNemar power for E05, E06, E08, E10, E11 and AUC power for E59 and rho test for E03 in docs/lab/round6/tools/power_recheck.py

## Phase 4: User Story 2 - flags and fixes (P1)

**Independent test**: every flagged row has a fix.

- [X] T007 [US2] Assign flags and generator-level fixes per entry in docs/lab/round6/tools/power_recheck.py and the table of docs/lab/round6/power-recheck.md

## Phase 5: User Story 3 - E63 margin (P2)

**Independent test**: E63 block with power at SD 0.10-0.25, normal and bootstrap, plus n or margin for 0.8.

- [X] T008 [US3] Implement the E63 normal and bootstrap non-inferiority power in docs/lab/round6/tools/power_recheck.py

## Phase 6: Polish

- [X] T009 Implement the Holm step-down simulation (m_round 18) in docs/lab/round6/tools/power_recheck.py
- [X] T010 Run the script twice under python -I and compare outputs; write docs/lab/round6/power-recheck.md
- [X] T011 Write specs/rp-175-r6-power-recheck/status.md

## Dependencies

T001 -> T002 -> T003 -> T004 -> (T005, T006) -> T007; T008 and T009 after T002; T010 after all; T011 last.
US1 is the MVP; US2 depends on US1; US3 is independent of US2.

## Parallel examples

T005 and T006 touch separate functions of one file and can be written in either order; T008 can be written beside T005.

## Phase 7: Convergence

- [X] T012 Add fixed-seed simulated power beside the approximate MDE for E32 (d 0.67, n 12) and E50 (d 0.8, 25 codes) in docs/lab/round6/tools/power_recheck.py per FR-003 (partial)
- [X] T013 Add a fixed-seed permutation critical Spearman rho (33 points, round alpha) for E03 in docs/lab/round6/tools/power_recheck.py per FR-003 (partial)
