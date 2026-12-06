# Tasks: E41 metamorphic census of metrics, engines and analyzers (MG-798, pre-build)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/e41-result.md
**Tests**: research.r6_e41 (named in the R6-143 prompt; test-first).

## Phase 1: Setup

- [X] T001 Freeze check: `python -I scripts/experiments/freeze.py --check` passes with E41's entry sha256 76e17d3c...8eec8 unchanged
- [X] T002 Allow tests/r6/e41/ in tools/repo_check/checks/no_python_tooling.cpp (Permanent, "tests of the E41 analysis in scripts/experiments/") and add test_e41.py to the experiment-tests list in tests/r6/end_user_paths/honesty-reasons.json

## Phase 2: Tests first (research.r6_e41)

- [X] T003 [US1] Write tests/r6/e41/test_e41.py: simulated studio CLI (catalog; `validity metamorphic` metric census with planted runs of every kind; `--component canary`); all declared pairs hold + canary flagged -> share 1, detectable rate stated, support; one planted violation -> pair named with seed and size, contrary; canary not flagged -> not_estimable; non-empty `skipped` -> not_estimable; unchecked pairs alone (product `incomplete`) do not void
- [X] T004 [US2] Add to tests/r6/e41/test_e41.py: per relation and family counts, inapplicable reasons (never passes), unchecked pairs (all unknown), identity counts; component verdicts read from planted files with a `fails` row -> contrary and listed with the file sha256
- [X] T005 [US1] Add to tests/r6/e41/test_e41.py: missing command and excluded call -> not_estimable; runner `validate` accepts every result; no network or process imports in the analysis
- [X] T006 Register CTest research.r6_e41 in tests/r6/experiments.cmake (PASS_REGULAR_EXPRESSION "r6_e41: OK", TIMEOUT 600)

## Phase 3: Analysis

- [X] T007 [US1] scripts/experiments/e41/analysis.py: catalog check, metric census call (`--cases 1000 --seed 20261203 --out <run>/counterexamples`), canary call, exclusions, skipped-metric mapping
- [X] T008 [US1] scripts/experiments/e41/analysis.py: pair states (held needs passed > 0), primary share and counts, rule-of-three detectable rate, pairs.json, outcome mapping with "not_applicable: check ..." mde
- [X] T009 [US2] scripts/experiments/e41/analysis.py: component verdict tables with sha256 (tests/r6/metamorphic/{engines,analyzers,export}/verdicts.json), per relation/family counts, inapplicable, counterexample sizes, identity, declarations sha256, DEVIATIONS
- [X] T010 [US1] Bounded dry run of the real entry with the slot binaries in tests/r6/e41/test_e41.py (cases limited by text replacement; never of record; skip line without midigenesis_ws)

## Phase 4: Verification

- [ ] T011 Build Release through the build token and run `ctest --preset agent-ninja-release -R "^(research\.r6_e41|governance\.r6_no_python_tooling|governance\.r6_test_honesty)$"`
- [ ] T012 [US3] RUN OF RECORD (OPEN, pre-build): after MG-769 passes, run `python -I scripts/experiments/run_experiment.py E41 --bin-root <evidence build>` from a clean tree and commit docs/lab/engineering/rounds/round6/results/E-41/ (result.md, manifest.json, pairs.json)

## Dependencies

T001-T002 -> T003-T006 -> T007-T009 -> T010 -> T011. T012 waits on MG-769.

## Implementation strategy

US1 (declared-pair census and canary) first; US2 adds component and per-relation detail; the run of record is the only open task.
