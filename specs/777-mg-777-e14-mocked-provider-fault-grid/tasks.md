---
description: "Task list for MG-777 E14 mocked provider fault grid"
---

# Tasks: E14 mocked provider fault grid

**Input**: specs/777-mg-777-e14-mocked-provider-fault-grid/ (plan.md, spec.md, research.md, data-model.md,
contracts/e14-grid.md, quickstart.md)
**Tests**: requested (test-first): `research.r6_e14`.
**Experiment order**: freeze check of E14 (runner), dry run on a planted root now, registered run on the evidence build
after MG-769 (T009).

## Phase 1: Setup

- [X] T001 Register `research.r6_e14` (TIMEOUT 300, PASS_REGULAR_EXPRESSION "r6_e14: OK", LABELS research, bins `--midigenesis`, `--studio-core`) in tests/r6/experiments.cmake

## Phase 2: User Story 1 - Every fault and policy ends in its documented state (P1)

**Independent test**: `research.r6_e14`.

- [X] T002 [US1] Write tests/r6/e14/test_e14.py (failing first): the 21-row expected table equals contracts/e14-grid.md; every written schedule is `mg.fault_schedule` v1 with only the keys the MG-656 data model allows for its class; AC1 planted matching observations give support (share 1.0, switches 0, resends 0); AC2 a label `live`, an uncertain cell with 2 calls and an undocumented state are each named and give contrary; AC3 one nondeterministic repeat is reported under determinism (not as a trial) and gives contrary; AC5 a missing `terminal_state` makes the cell `unobservable:terminal_state` and gives not_estimable; command discovery finds a planted catalog command with `--provider` and its `--retry-policy` option and none on the real catalog; AC4 dry run of the real E14 entry on a planted root (tests/r6/runner/entry_plant.py) with the slot binaries gives not_estimable with 21 coverage rows, a catalog call in attempts.jsonl and no prompt or reply text in result.json
- [X] T003 [US1] Implement scripts/experiments/e14/analysis.py: FAULTS, POLICIES, EXPECTED (the contract table), `schedule(fault)`, `discover(catalog)`, `observe(code, env)`, `classify(observations)` and `analyze(ctx)` (catalog via `ctx.studio("release", "midigenesis_ws", ["--help"])`, schedules under ctx.out_dir/schedules, 1 + 10 runs per cell, exclusions for crash/timeout, outcome per FR-005)

## Phase 3: Polish

- [X] T004 [P] Add the e14 row to scripts/experiments/README.md
- [X] T005 Dry run on this checkout `python -I scripts/experiments/run_experiment.py E14 --dev-bin build/windows-msvc-ninja/Release` (out/r6-dry, never of record); record the outcome in the dev evidence
- [X] T006 Reconfigure, build and run `ctest -R "^research\.r6_e14$"` through the build token; dev evidence .autonomy/evidence/MG-777/dev/
- [X] T007 Check governance.r6_runner and governance.r6_corpus_loader (single-reader scan of scripts/experiments) still pass with the new e14 folder
- [X] T008 Confirm zero outbound connections: the analysis starts no process other than the studio CLI and opens no socket (code scan in the test)
- [ ] T009 After MG-769 (not in this pre-build): registered run `--bin-root {main}/out/r6-evidence/<commit>` and result docs/lab/engineering/rounds/round6/results/E-14/result.md

## Dependencies

T001 -> T002 -> T003 -> T004..T008; T009 waits on MG-769.
Parallel: T004 with T005.

## Implementation strategy

MVP is US1 on planted observations and the dry run; T009 is the run of record.

## Phase 4: Convergence

- [X] T010 Report RT-C12-2 when observable: read a `form_check` value (passed true/false) from the envelope of normally ended cells and give the failing share with the >10% verdict in scripts/experiments/e14/analysis.py; test it in tests/r6/e14/test_e14.py per FR-004 (partial)
- [X] T011 Align data-model.md's Result keys with the written ones (`n_cells` instead of `cells`, secondary `label`) per plan: data model (partial)
