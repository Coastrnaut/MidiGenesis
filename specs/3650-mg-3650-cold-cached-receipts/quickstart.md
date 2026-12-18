# Quickstart: MG-3650

1. Build Release (agent-ninja-release, through the build token).
2. Run `ctest --preset agent-ninja-release -R "experiment_(receipts|runner_fixes|coverage|arm|scaffold)|review_queue_unit|morph"`.
3. receipts_test.py prints one line per case:
   - the speed success case;
   - each refusal code;
   - the experiment cold run then warm rerun (receipt 1 unchanged, report copies 1 and 2);
   - Morph cold then warm with a history folder.

## Recorded results

- receipts_test.py: OK.
  - Write-once numbering and cache states passed.
  - The speed comparison paired 3+3 cold runs (B/A wall 0.6, CPU 0.625). It refused arm_mixed, cpu_scope (planted
    containing-job scope), not_alternating, not_cold (planted warm, and mixed), too_few, unpaired and damaged.
  - Experiment: run-0001 cold and run-0002 warm (reused 1). Receipt 1 and report copy 1 were byte-identical after the
    rerun, the decisions were equal, and the real warm receipt was refused.
  - Morph with one history folder: run-0001 cold, then run-0002 warm (reused 102, computed 0), with the same MIDI per
    setting.
- Regression ctest `experiment|review|morph|entry_points|thin_wrappers|score_batch|chart_review|deliver|accept`: 66/66
  passed, including governance.r7_thin_wrappers, core.experiment_entry_points, core.experiment_runner_fixes and
  core.experiment_receipts.
- `ctest --preset agent-ninja-product`: 2367/2367 passed (export.musicxml_xsd skipped as usual).
- After merging origin/proto/1217 at da41a168a: rebuilt, and the regression set passed 67/67, including
  core.experiment_receipts.
- Converge: no gaps, so tasks.md was left as it was.
