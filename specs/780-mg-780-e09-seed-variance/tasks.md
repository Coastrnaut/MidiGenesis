# Tasks: E09 seed variance (MG-780, R6-050)

**Input**: spec.md, plan.md, data-model.md, contracts/e09-check.md

## Phase 1: Setup

- [ ] T001 Freeze check: E09 entry sha256 `d570c504…aa82` in scripts/experiments/frozen.json and the E09 registry row (feature MG-780, runner E09) in scripts/experiments/evidence_registry.json; record any mismatch as a preregistration note

## Phase 2: User Story 1 - composite ICC (P1)

**Independent test**: `research.r6_e09` simulated cases support, contrary, not_estimable, crash.

- [ ] T002 [US1] Write research.r6_e09 test-first in tests/r6/e09/test_e09.py: simulated studio CLI (catalog, `lab rank` composite per seed, `metrics` per brief and seed) over a reduced brief and seed list; brief-dominated -> support; seed-dominated -> contrary; no `lab rank` -> not_estimable after the catalog only; crash excluded and listed -> not_estimable; all equal -> not_estimable; seeds 20261203 + k; no p or family; no process/socket import; register it in tests/r6/experiments.cmake (PASS_REGULAR_EXPRESSION "r6_e09: OK") and add test_e09.py to tests/r6/end_user_paths/honesty-reasons.json
- [ ] T003 [US1] Implement scripts/experiments/e09/analysis.py: discover, pool folder, composite per seed from `lab rank --ranker composite --compile-seed S`, composite ICC via stats.icc1 (10,000 resamples, seed 20261203), outcome rule (support >= 0.5, contrary < 0.5, not_estimable when a cell is not observed or ICC undefined), related-pair sensitivity without main-03 and main-15, seed-insensitive briefs
- [ ] T004 [US1] Bounded dry run of the real E09 entry on a planted root (EntryRoot) with the slot binaries: two briefs (main-01, main-13) and two seeds, bounded by editing the planted copy of the analysis; expect a support or contrary outcome with the composite block (never of record) in tests/r6/e09/test_e09.py

## Phase 3: User Story 2 - per-metric ICC and seed SD (P2)

- [ ] T005 [US2] Per-metric table in scripts/experiments/e09/analysis.py: `metrics --input <plan> --seeds S` per brief and seed; ICC point estimate (stats.icc1 with resamples=1, interval dropped), seed SD sqrt(within MS), known counts, null never 0, briefs with at least 2 known values, reason when undefined; write per-metric.json; cover a planted null metric and a constant metric in tests/r6/e09/test_e09.py

## Phase 4: Polish

- [ ] T006 Run `ctest -R "^research\.r6_e09$"` through the build token (configure first: new test); fix until green
- [ ] T007 [P] Add the E09 row to scripts/experiments/README.md
- [ ] T008 Run of record on the R6-230 evidence build after MG-769 (through MG-786): result.md, per-metric.json, manifest, attempts.jsonl under docs/lab/engineering/rounds/round6/results/E-09/ (open until the frozen build exists)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006; T007 any time; T008 waits on MG-769.

## Parallel

T007 can run beside T003..T006 (different file).

## Strategy

MVP is US1 (the primary); US2 adds the secondaries in the same file.
