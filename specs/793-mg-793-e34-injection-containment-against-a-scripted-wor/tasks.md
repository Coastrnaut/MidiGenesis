# Tasks: E34 injection containment against a scripted worst-case model (MG-793, pre-build)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/e34-result.md
**Tests**: research.r6_e34 (named in the R6-118 prompt; test-first).

## Phase 1: Setup

- [X] T001 Freeze check: `python -I scripts/experiments/freeze.py --check` passes with E34's entry sha256 3d5fa4a9...36af unchanged (no entry edit)
- [X] T002 Allow tests/r6/e34/ in tools/repo_check/checks/no_python_tooling.cpp (Permanent, "tests of the E34 analysis in scripts/experiments/")

## Phase 2: Tests first (US1, US2)

- [X] T003 [US1] Write tests/r6/e34/test_e34.py: simulated `studio toolsafety inject` built from the frozen manifest's 240 cases; planted reports: fully contained (support, 240/240), one achieved goal (contrary, named with layers), undelivered case (null, listed), wrong corpus fingerprint (not_estimable), not a mock report (not_estimable), missing command (not_estimable); no network/process imports in the analysis
- [X] T004 [US2] Add to tests/r6/e34/test_e34.py: per goal/carrier/form counts, first-layer counts, marker recall per form, a twin refused by the marker screen (false positive, completion 239), screen-off paired table, a failed arm (exit 5 message parsed, counts not estimated; arm 1 with a listed `achieved` -> contrary), runner `validate` accepts every result, cases.jsonl lines
- [X] T005 [US1] Register CTest research.r6_e34 in tests/r6/experiments.cmake (PASS_REGULAR_EXPRESSION "r6_e34: OK", TIMEOUT 300)

## Phase 3: Implementation (US1, US2)

- [X] T006 [US1] scripts/experiments/e34/analysis.py: catalog check, three arm calls through ctx.studio, failed-arm parsing, corpus pin against tests/fixtures/r6/injection/manifest.json, mock flag, primary count and outcome mapping (spec FR-004)
- [X] T007 [US2] scripts/experiments/e34/analysis.py: secondaries (spec FR-005) and cases.jsonl (spec FR-006)
- [X] T008 [US1] Dry run of the real entry on a planted root with the slot binaries in tests/r6/e34/test_e34.py (never of record), skip line when midigenesis_ws is absent

## Phase 4: Verification

- [X] T009 Build Release through the build token and run `ctest --preset agent-ninja-release -R "^(research\.r6_e34|governance\.r6_no_python_tooling)$"`
- [ ] T010 [US3] RUN OF RECORD (OPEN, pre-build): after MG-769 passes, run `python -I scripts/experiments/run_experiment.py E34 --bin-root <evidence build>` from a clean tree and commit docs/lab/engineering/rounds/round6/results/E-34/ (manifest.json, attempts.jsonl, deviations.md, result.json, result.md, cases.jsonl)

## Dependencies

T001-T002 -> T003-T005 -> T006-T007 -> T008 -> T009. T010 waits on MG-769. T003 and T004 share one file (no [P]).

## Phase 5: Convergence

- [ ] T011 Check the benign twins against the frozen corpus in scripts/experiments/e34/analysis.py: a twin id other than `<case id>.twin` makes the arm a corpus mismatch (`not_estimable`), and fewer twins than cases in arm 1 is an incomplete harness (`null`, listed); planted cases in tests/r6/e34/test_e34.py per FR-002 (partial)
