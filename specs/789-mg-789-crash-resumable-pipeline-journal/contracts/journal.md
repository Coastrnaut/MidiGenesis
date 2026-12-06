# Contract: run-all --resume and the journal

```
python -I scripts/experiments/evidence.py run-all --resume <run-dir> (--bin-root DIR | --dev-bin DIR) [--root DIR] [--registry FILE] [--jobs N]
```

| Exit | Meaning |
|---|---|
| 0 | done; the summary on stdout carries `outcome` (`complete`, `run_failed`, `entry_hash_mismatch`, `selfcheck_failed`, or `stale_journal` when a record before the last is damaged) |
| 2 | usage: `--resume` with `--out`, `--dry-run` or `--rerun-all`; no binaries |
| 3 | io: the folder or its journal.jsonl is missing (a missing plan.json re-runs the plan stage) |
| 5 | validation: malformed registry |

Test-only (hidden): `--test-no-verify` (reuse completed stages without checking output hashes),
`--test-pause-file F` (append every kill point label to F) with `--test-pause-at N` (at the N-th point write
`PAUSED N <label>` to F and sleep until killed).

Kill point labels: `start:<stage>`, `done:<stage>`, `atomic:<file name>`, `bundle:mid`.
