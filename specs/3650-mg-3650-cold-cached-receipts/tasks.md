# Tasks: MG-3650 · Immutable cold and cached run receipts

**Input**: spec.md, plan.md, research.md, data-model.md and contracts/cli.md in this folder.

## Phase 1: Foundational

- [x] T001 Create scripts/experiments/review/receipts.py with:
  - `cpu_seconds()` and `process_cpu()`, moved from experiment.py;
  - the own-scope list;
  - `cache_state(reused, computed)`;
  - `build(...)`, which returns the `mg.run.receipt/1` body plus its mg_evidence fingerprint and records `cpu_seconds` as null outside the own scope;
  - `write_numbered(folder, prefix, data)`, which opens with "xb" and moves to the next number on collision;
  - `write(folder, receipt)`;
  - `speed(arms)`, with the codes in research R4;
  - a `speed` command line.
  Add receipts.py to `_experiment_files` in src/CMakeLists.txt.
- [x] T002 In scripts/experiments/review/review_evidence.py, have MeasurementCache count `stored_hits` (history-folder reads) and `computed` (compute calls), and add both to the `cache` block in finish().

## Phase 2: User Story 1 - Every run leaves a receipt (P1)

- [x] T003 [US1] In scripts/experiments/review/experiment.py, re-export the CPU helpers from receipts. In save(), for a final reason:
  - write `reports/result-NNNN.json`;
  - then write `receipts/run-NNNN.json`, with cache counts from scored unique rows, wall = elapsed, CPU and scope, workers, hashes split into binaries and scripts (plus receipts.py), and inputs;
  - put `receipt` into result.json.
- [x] T004 [US1] In scripts/experiments/review/morph.py:
  - add `--receipts DIR`;
  - measure wall and CPU around the run;
  - take the cache counts from the result's `cache` block (pass `cache=report.get("cache")` through in morph()), plus the resumed rows;
  - print `run_receipt`;
  - write it to DIR, or to HISTORY/receipts when `--history` is given.

## Phase 3: User Story 2 - Paired cold speed claims (P1)

- [x] T005 [US2] Write scripts/experiments/review/tests/receipts_test.py:
  - synthetic receipts for the success case and the refusals not_cold (planted warm), cpu_scope (planted containing-job scope), too_few, unpaired, not_alternating, damaged and arm_mixed;
  - write-once collision;
  - on funk-002, an experiment cold run then warm rerun (receipt 1 byte-identical, two report copies, the speed command refusing the warm receipt);
  - Morph run twice with one history folder (cold, then warm).
  Register it as core.experiment_receipts in tests/cli/CMakeLists.txt.

## Phase 4: Polish

- [x] T006 Build Release. Run core.experiment_receipts and the regression tests (experiment_*, review_queue_unit, morph, entry points, governance.r7_thin_wrappers). Then run agent-ninja-product. Record the results in quickstart.md.

## Dependencies

T001 and T002, then T003 and T004, then T005, then T006.
