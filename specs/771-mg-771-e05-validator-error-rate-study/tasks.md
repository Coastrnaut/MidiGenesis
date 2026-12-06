# Tasks: E05 validator error-rate study (MG-771, R6-021)

**Input**: spec.md, plan.md, data-model.md, contracts/e05-classes.md

## Phase 1: Setup

- [X] T001 Freeze check: E05 entry sha256 `3f5b21d2…a635` in scripts/experiments/frozen.json and the E05 registry row (feature MG-771, runner E05) in scripts/experiments/evidence_registry.json; note any preregistration mismatch

## Phase 2: Foundational

- [X] T002 Item generator in scripts/experiments/e05/analysis.py: the 18 frozen class rules of contracts/e05-classes.md (12 invalid, 6 valid), item draw (song (i mod 24) + 1 onward, seed 20261203 + 1000 x (k + 1) + i, skip rule), items written to the output folder and listed in items.json with class, label, song, seed, sha256

## Phase 3: User Story 1 - false-pass rate (P1)

**Independent test**: `research.r6_e05` simulated validators: all rejected -> support; planted false passes -> contrary; no `plan lint` -> not_estimable.

- [X] T003 [US1] Write research.r6_e05 test-first in tests/r6/e05/test_e05.py: generator determinism (same sha256 list twice, 900 items, 50 per class, 600 invalid, every item differs from its song), simulated studio CLI cases (support with p = 0.95^n, contrary on planted false passes, not_estimable without plan lint, crash excluded and listed), raw p only, a labelled stand-in for stats.binomial_exact while MG-721 is not on main; register in tests/r6/experiments.cmake and honesty-reasons.json
- [X] T004 [US1] Implement the lint pass, exit classification (0 pass, 2..10 reject, 1 internal reject, other or timeout excluded), primary (Wilson, stats.binomial_exact p_less against 0.05, MDE) and the outcome order in scripts/experiments/e05/analysis.py
- [X] T005 [US1] Bounded run of analyze() with the slot binaries through the runner's Context on two items per class (development only, never of record): every invalid item rejected or listed, every valid item passed or listed; and the real-entry dry run on a planted root ends `not_run: method_not_validated` while validated_methods.json is absent (tests/r6/e05/test_e05.py)

## Phase 4: User Story 2 - secondaries (P2)

- [X] T006 [US2] False-reject rate (Wilson), per-class rates, internal-error rejects, patch-path visibility (`plan apply --replace --dry-run` per invalid item) and per-class.json in scripts/experiments/e05/analysis.py; planted cases (a false reject, an invisible patch, an internal error) in tests/r6/e05/test_e05.py

## Phase 5: Polish

- [X] T007 Run `ctest -R "^research\.r6_e05$"` through the build token; fix until green
- [X] T008 [P] Add the E05 row to scripts/experiments/README.md
- [X] T009 Report the METER 4/0 `studio.internal` finding to the lead (final report) with evidence and an acceptance test proposal
- [ ] T010 Run of record on the R6-230 evidence build after MG-769 and MG-721 (through MG-786): result.md, per-class.json, items.json, manifest, attempts.jsonl under docs/lab/engineering/rounds/round6/results/E-05/ (open until the frozen build exists)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007; T008, T009 any time; T010 waits on MG-769 and MG-721.

## Parallel

T008 beside T004..T007.

## Strategy

MVP is US1; US2 adds the secondaries in the same file.
