# Implementation Plan: Immutable cold and cached run receipts

**Branch**: `feat/mg-3650-run-receipts` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

A new short module, scripts/experiments/review/receipts.py, holds the receipt pieces:

- the own-scope CPU reading, moved from experiment.py, with experiment.py keeping its names;
- the cache state;
- the receipt body with its hash, made through mg_evidence like every other fingerprint;
- the write-once numbered writer;
- the `speed` command.

The experiment runner writes the numbered report copy and the receipt when a run finishes or stops. Morph's command
line does the same through `--receipts DIR` (by default HISTORY/receipts when `--history` is given), and always prints
the receipt as `run_receipt`.

The measurement cache (review_evidence.MeasurementCache) adds two counts to its existing `cache` block: `stored_hits`
(measurements reused from the history folder) and `computed` (measurements made in this run). Morph passes that block
through, so its receipt can tell cold from warm.

## Technical Context

- **Language**: Python 3.12 in the experiment pipeline, the named Python exception. The module is about 150 lines.
  Hashing and canonical JSON go through review_evidence, which calls mg_evidence (C++), so there is no hashlib, no
  sort_keys and no schema functions (governance.r7_thin_wrappers).
- **Files**:
  - scripts/experiments/review/receipts.py (new, and added to the `_experiment_files` list in src/CMakeLists.txt);
  - scripts/experiments/review/experiment.py: save() at the end of a run, and the CPU helpers re-exported;
  - scripts/experiments/review/morph.py: the CLI options, the receipt, and the cache block passed through;
  - scripts/experiments/review/review_evidence.py: the two counters.
- **Tests**: scripts/experiments/review/tests/receipts_test.py, registered as `core.experiment_receipts` in
  tests/cli/CMakeLists.txt. It holds:
  - synthetic receipts for the speed cases;
  - one cold run and one warm rerun on the funk-002 dev fixture;
  - one Morph run with a history folder run twice (cold, then warm).
- **Regression**: core.experiment_runner_fixes, core.experiment_coverage, core.experiment_arm,
  core.experiment_scaffold, core.review_queue_unit, the morph tests and the entry-point pack.

## Constitution Check

| Principle | How the plan meets it |
|-----------|-----------------------|
| II. Offline and deterministic | No network. Receipts are local files. |
| Tooling rule (Python stays brief) | One small module. Hashing and canonical JSON go through the C++ tool. |
| VI. No unsupported claims | Speed claims are refused unless there are 3 or more paired cold runs per arm with own-scope CPU. |
| Evidence never overwritten | Files are opened for exclusive creation only, and new numbers are used on collision. |

Gate result: PASS.

## Project Structure

```
scripts/experiments/review/{receipts.py (new), experiment.py, morph.py, review_evidence.py}
scripts/experiments/review/tests/receipts_test.py (new)
src/CMakeLists.txt (install list), tests/cli/CMakeLists.txt (test)
```

## Complexity Tracking

A new file rather than an addition to an existing one. Run receipts are a separate concern from the coverage receipts
in coverage.py, and both the runner and Morph import them, so one small module is clearer than spreading the code over
two files.
