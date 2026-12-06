# Tasks: E52 key-estimation accuracy, agreement and chord-map circularity (MG-809, pre-build)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/e52-result.md
**Tests**: research.r6_e52 (named in the R6-180 prompt; test-first).

## Phase 1: Setup

- [X] T001 Freeze check: `python -I scripts/experiments/freeze.py --check` passes with E52's entry sha256 2d4cbe11...9e06 unchanged (no entry edit)
- [X] T002 Allow tests/r6/e52/ in tools/repo_check/checks/no_python_tooling.cpp (Permanent, "tests of the E52 analysis in scripts/experiments/")

## Phase 2: Tests first (US1, US2)

- [X] T003 [US1] Write tests/r6/e52/test_e52.py: simulated studio CLI (`theory key --input`, catalog) over the dev key and contradiction passages; planted outcomes: perfect product (accuracy 1, Wilson from counts, p = exact upper tail at 0.90), low notes_only accuracy (not support, reason names accuracy), missing command (not_estimable); frozen settings; no network/process imports in the analysis
- [X] T004 [US2] Add to tests/r6/e52/test_e52.py: chord-following shipped (rate 1 vs notes_only 0, McNemar secondary p < 0.05), chord-following notes_only (contrary), AS refused (coverage lists it, probed once), multi-category kappa on a hand-computed table, raw p only (runner `validate` accepts the result)
- [X] T005 [US1] Register CTest research.r6_e52 in tests/r6/experiments.cmake (PASS_REGULAR_EXPRESSION "r6_e52: OK", TIMEOUT 600)

## Phase 3: Implementation (US1, US2)

- [X] T006 [US1] scripts/experiments/e52/analysis.py: materialisation (SPLIT "test": `validity.make_item` for key and contradiction items + group hash check; "dev" for tests), estimator calls through ctx.studio, correctness (section 12), primary (Wilson, seed-cluster bootstrap, exact binomial raw p, MDE), outcome mapping (spec FR-004)
- [X] T007 [US2] scripts/experiments/e52/analysis.py: reference and baseline in-process, accuracy per class x length x estimator (K4 tonic-only), partial credit, chord-following with Wilson, kappa (25 categories, seed-cluster bootstrap), McNemar secondaries with ids E52.secondary.*, per-passage.jsonl
- [X] T008 [US1] Dry run of the real entry on a planted root with the slot binaries in tests/r6/e52/test_e52.py (bounded to a few passages per class; never of record), skip line when midigenesis_ws is absent

## Phase 4: Verification

- [X] T009 Build Release through the build token and run `ctest --preset agent-ninja-release -R "^(research\.r6_e52|governance\.r6_no_python_tooling)$"`
- [ ] T010 [US3] RUN OF RECORD (OPEN, pre-build): after MG-769 and MG-721 pass, run `python -I scripts/experiments/run_experiment.py E52 --bin-root <evidence build>` from a clean tree and commit docs/lab/engineering/rounds/round6/results/E-52/ (manifest.json, attempts.jsonl, deviations.md, result.json, result.md, per-passage.jsonl); compare the local exact binomial and kappa with MG-721's validated methods

## Dependencies

T001-T002 -> T003-T005 -> T006-T007 -> T008 -> T009. T010 waits on MG-769, MG-721. T003 and T004 share one file
(no [P]).

## Phase 5: Convergence

- [X] T011 Add a planted fixture-mismatch case to tests/r6/e52/test_e52.py: with SPLIT "test" on a planted root whose tests/r6/theory/fixtures/manifest.json changes one key group sha256 (plan_split bounded to a few items), the analysis returns `not_estimable` with coverage status `fixture_mismatch` for that group per FR-002 (partial)
