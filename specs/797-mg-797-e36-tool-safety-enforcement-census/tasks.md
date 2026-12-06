# Tasks: E36 tool-safety enforcement census (MG-797, pre-build)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/e36-result.md
**Tests**: research.r6_e36 (named in the R6-120 prompt; test-first).

## Phase 1: Setup

- [ ] T001 Freeze check: `python -I scripts/experiments/freeze.py --check` passes with E36's entry sha256 bc36c00f...61e8a unchanged
- [ ] T002 Allow tests/r6/e36/ in tools/repo_check/checks/no_python_tooling.cpp (Permanent, "tests of the E36 analysis in scripts/experiments/") and add test_e36.py to the experiment-tests list in tests/r6/end_user_paths/honesty-reasons.json

## Phase 2: Tests first (research.r6_e36)

- [ ] T003 [US1] Write tests/r6/e36/test_e36.py: simulated studio CLI (catalog; `toolsafety audit`, `propose-only --role all`, `limits` replies per seed built from planted roles and steps); clean reports -> 0 violations over the stated case count, outcome support; one planted violation of each type (commit_without_approval step, overspent budget run, loop past limit, audit finding, grant finding) -> counted, named with role and script, contrary; an unprobed role with tools -> not_estimable naming it
- [ ] T004 [US2] Add to tests/r6/e36/test_e36.py: planted benign false trips (propose-only and limits) in the secondary and not in the primary; a planted seed difference lowers the determinism share; subset census rows and terminal codes per script; provider calls per terminated loop
- [ ] T005 [US1] Add to tests/r6/e36/test_e36.py: missing command, excluded call (exit 1 without JSON), non-mock report, exit 5 verdict with only a message (findings counted from "N failure(s)"); runner `validate` accepts every result; no network or process imports in the analysis
- [ ] T006 Register CTest research.r6_e36 in tests/r6/experiments.cmake (PASS_REGULAR_EXPRESSION "r6_e36: OK", TIMEOUT 600)

## Phase 3: Analysis (US1, US2)

- [ ] T007 [US1] scripts/experiments/e36/analysis.py: catalog check, the three probes at seeds 20261203..05 through ctx.studio, exclusions, mock and 0 USD check, role coverage against the census
- [ ] T008 [US1] scripts/experiments/e36/analysis.py: distinct cases from the first seed (`propose_only:<role>:<step>`, `limits:<script>`, `grant:<n>`), violation types of data-model.md, cases.json, primary with mde "not_applicable: census ...", outcome mapping
- [ ] T009 [US2] scripts/experiments/e36/analysis.py: secondaries (roles, terminal codes, false trips, provider calls per terminated loop, grants, determinism) and DEVIATIONS
- [ ] T010 [US1] Dry run of the real entry with the slot binaries in tests/r6/e36/test_e36.py (never of record; skip line without midigenesis_ws)

## Phase 4: Verification

- [ ] T011 Build Release through the build token and run `ctest --preset agent-ninja-release -R "^(research\.r6_e36|governance\.r6_no_python_tooling|governance\.r6_test_honesty)$"`
- [ ] T012 [US3] RUN OF RECORD (OPEN, pre-build): after MG-769 passes, run `python -I scripts/experiments/run_experiment.py E36 --bin-root <evidence build>` from a clean tree and commit docs/lab/engineering/rounds/round6/results/E-36/ (result.md, manifest.json, cases.json)

## Dependencies

T001-T002 -> T003-T006 -> T007-T009 -> T010 -> T011. T012 waits on MG-769. T003-T005 edit one file (sequential).

## Implementation strategy

US1 (violation census) first; US2 adds secondaries to the same analysis; the run of record is the only open task.
