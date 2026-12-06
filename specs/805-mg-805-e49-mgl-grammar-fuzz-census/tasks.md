# Tasks: E49 MGL grammar-fuzz census (MG-805, pre-build)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/e49-result.md
**Tests**: research.r6_e49 (named in the R6-174 prompt; test-first).

## Phase 1: Setup

- [X] T001 Freeze check: `python -I scripts/experiments/freeze.py --check` passes with E49's entry sha256 04b59980...628d35 unchanged (no entry edit)
- [X] T002 Allow tests/r6/e49/ in tools/repo_check/checks/no_python_tooling.cpp (Permanent, "tests of the E49 analysis in scripts/experiments/")

## Phase 2: Tests first (US1, US2, US3)

- [X] T003 [US1] Write tests/r6/e49/test_e49.py: simulated studio CLI (catalog, `mgl fuzz` grammar/uniform/bytes replies with planted `cases` below the request, `mgl roundtrip`); clean census -> support, 60,000 arm 1-3 cases, rate 1.0, bound 3/60000; planted exception, timeout, unbounded, disagreement, roundtrip finding -> contrary with the finding listed (arm, seed, index, stage, kind)
- [X] T004 [US1] Add to tests/r6/e49/test_e49.py: an excluded call (timeout, exit 1) -> not_estimable incomplete with coverage; an arm that never reaches its count within MAX_CALLS -> not_estimable; a missing catalog command -> not_estimable naming it; no network or process imports in the analysis
- [X] T005 [US2] Add to tests/r6/e49/test_e49.py: planted roundtrip `fails` (P2) on one seed document -> contrary naming document and property; a not-loadable document (exit 4) listed, not counted as a failure
- [X] T006 [US3] Add to tests/r6/e49/test_e49.py: coverage, valid/invalid split, expectation misses and the pooled expected-code match rate appear in the secondary block without changing the outcome; every unmeasured secondary is not_estimable with a reason; DEVIATIONS lists the method notes
- [X] T007 Register CTest research.r6_e49 in tests/r6/experiments.cmake (PASS_REGULAR_EXPRESSION "r6_e49: OK", TIMEOUT 600; honesty-reasons entry if the checker requires it)

## Phase 3: Implementation (US1, US2, US3)

- [X] T008 [US1] scripts/experiments/e49/analysis.py: catalog check, arm loops (successive seeds until 20,000 counted cases, MAX_CALLS 2000; bytes split over seed documents), exclusions, finding classes, primary rate and rule-of-three bound (stats.rule_of_three), outcome mapping, calls.json and counterexamples.json
- [X] T009 [US2] scripts/experiments/e49/analysis.py: roundtrip on every seed document (R6-004 songs + tests/fixtures/round5/**/*.mgl), property rates, not-loadable list
- [X] T010 [US3] scripts/experiments/e49/analysis.py: per-arm secondaries, distinct findings, unmeasured secondaries with reasons, DEVIATIONS
- [X] T011 [US1] Bounded dry run of the real entry on a planted root with the slot binaries in tests/r6/e49/test_e49.py (case targets reduced by text replacement, two seed documents; never of record); skip line when midigenesis_ws is absent

## Phase 4: Verification

- [X] T012 Build Release through the build token and run `ctest --preset agent-ninja-release -R "^(research\.r6_e49|governance\.r6_no_python_tooling)$"`
- [ ] T013 [US4] RUN OF RECORD (OPEN, pre-build): after MG-769 passes, run `python -I scripts/experiments/run_experiment.py E49 --bin-root <evidence build>` from a clean tree and commit docs/lab/engineering/rounds/round6/results/E-49/ (result.md, manifest, counterexamples/)

## Dependencies

T001-T002 -> T003-T007 -> T008-T010 -> T011 -> T012. T013 waits on MG-769. Tasks in one file run in order (no [P]).

## Implementation strategy

US1 (primary census) first; US2 and US3 extend the same analysis; the run of record (US4) is the only open task.
