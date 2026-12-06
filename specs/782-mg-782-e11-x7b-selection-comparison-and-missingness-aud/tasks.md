# Tasks: E11 X7b selection comparison and missingness audit (MG-782, R6-052)

**Input**: spec.md, plan.md, data-model.md, contracts/e11-census.md

## Phase 1: Setup

- [X] T001 Freeze check: confirm E11's entry sha256 `ca4a2b6a…6fb1` in scripts/experiments/frozen.json and the registry entry (feature MG-782, runner E11) in scripts/experiments/evidence_registry.json (no registry change needed)

## Phase 2: User Story 1 - census (P1)

- [X] T002 [US1] Write research.r6_e11 test-first in tests/r6/e11/test_e11.py: simulated studio CLI (complete census -> support with 48 pools and 4 rankers; missing ranking, crash -> not_estimable naming the cell; no rank command -> not_estimable 192 rows; paper figures differ -> contrary; no process/socket import; census without p or interval) and a dry run of the real E11 entry on a planted root (not_estimable, 192 cells, the catalog the only studio call before adherence); register in tests/r6/experiments.cmake
- [X] T003 [US1] Implement scripts/experiments/e11/analysis.py: discover, pools (24 songs x a|b, 32 seeds from base 20261203), pass value via `studio adherence` once per pool, rank per cell, Kendall tau-b, conflict, missingness, composite top-3 vs random expectation, outcome and coverage
- [X] T004 [US1] Run `ctest -R "^research\.r6_e11$"` through the build token; fix until green

## Phase 3: Polish

- [X] T005 Add E11 to the experiments section of scripts/experiments/README.md if it lists analyses
- [ ] T006 Run of record on the R6-230 evidence build after MG-769 (through MG-786): result.md, manifest, attempts.jsonl under docs/lab/engineering/rounds/round6/results/E-11/ (open until the frozen build exists)

## Dependencies

T002 before T003; T006 waits on MG-769 and MG-720.

## Converge (2026-12-05)

Pre-built before MG-769; pass needs the frozen-build run after MG-769, in bulk through MG-786. Every task except T006
(the run of record on the R6-230 evidence build) is done; no other unbuilt work against the spec.
