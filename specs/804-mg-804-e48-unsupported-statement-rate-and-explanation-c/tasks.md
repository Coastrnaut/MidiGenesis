# Tasks: E48 critique checker validity, stored-critique support and explanation consistency (MG-804, pre-build)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/e48-result.md
**Tests**: research.r6_e48 (named in the R6-164 prompt; test-first).

## Phase 1: Setup

- [X] T001 Freeze check: `python -I scripts/experiments/freeze.py --check` passes with E48's entry sha256 e418ede1...bd8c unchanged (no entry edit)
- [X] T002 [P] Allow tests/r6/e48/ in tools/repo_check/checks/no_python_tooling.cpp (Permanent, "tests of the E48 analysis in scripts/experiments/")
- [X] T003 [P] Write tests/r6/e48/stored-fact-map.json (D3): alias -> registry metric id for the stored S4 guard facts, frozen before any stored data is read by E48

## Phase 2: Tests first

- [X] T004 [US1] Write tests/r6/e48/test_e48.py: simulated `critique check` over the frozen 600 statements answering from a label function; perfect checker (support, recall 1, false-flag 0), blind to contradicted (contrary), 3% over-flagging (contrary), missing commands and a manifest mismatch (not_estimable); no network/process imports in the analysis
- [X] T005 [US2] Add to test_e48.py: stage 2 withheld when stage 1 fails; a synthetic stand-in for the stored items (corpus absent -> stored arm not run with reason); planted mock contradicted and faithful mock none; critic arm counts; splitter recall from fact_id matches
- [X] T006 [US3] Add to test_e48.py: simulated consistency envelopes give the song totals (2 flips over 40 unchanged, repeat identical)
- [X] T007 Register CTest research.r6_e48 in tests/r6/experiments.cmake (PASS_REGULAR_EXPRESSION "r6_e48: OK", TIMEOUT 600)

## Phase 3: Implementation

- [X] T008 [US1] scripts/experiments/e48/analysis.py: catalog check, R6-211 manifest verification, one `critique check` per statement with `--facts facts.json --facts-song`, statement verdicts (D1), recall, false-flag rate, not-checkable share, outcome mapping
- [X] T009 [US2] scripts/experiments/e48/analysis.py: stage 2 arms (stored via corpus loader and stored_subset.item_object with the fact map; mock faithful and planted; critic via `critique run` then `critique check --input`), splitter recall, per-item counts; withheld when stage 1 fails
- [X] T010 [US3] scripts/experiments/e48/analysis.py: `critique consistency` per song at seeds 20261203..20261207, totals, repeat identity count
- [ ] T011 [US1] Bounded dry run of the real entry on a planted root with the slot binaries in test_e48.py (a few statements and two songs; never of record), skip line without midigenesis_ws

## Phase 4: Verification

- [ ] T012 Run `ctest --preset agent-ninja-release -R "^(research\.r6_e48|governance\.r6_no_python_tooling)$"` (count check `-N -R "^research\.r6_e48$"` gives 1)
- [ ] T013 [US4] RUN OF RECORD (OPEN, pre-build): after MG-769 passes, run `python -I scripts/experiments/run_experiment.py E48 --bin-root <evidence build>` from a clean tree with the recorded corpus present and commit docs/lab/engineering/rounds/round6/results/E-48/

## Dependencies

T001-T003 -> T004-T007 -> T008-T010 -> T011 -> T012. T013 waits on MG-769.

## Strategy

MVP: US1 (stage-1 check). Then US2/US3 descriptive parts. US4 is the open run of record.
