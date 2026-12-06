# Contract: `scripts/experiments/evidence.py` (MG-786)

```text
python -I scripts/experiments/evidence.py check        [--root DIR] [--registry FILE]
python -I scripts/experiments/evidence.py registry --write [--root DIR]
python -I scripts/experiments/evidence.py run-all [--out DIR] [--dry-run] [--only Exx] [--rerun-all] [--jobs N]
          [--bin-root DIR | --dev-bin DIR] [--root DIR] [--registry FILE] [--clock UTC]
```

stdout: one JSON document (check: `{schema, outcome, problems[]}`; `--dry-run`: the plan; run-all: the summary).
`run-all` also writes `<out>/plan.json`, `<out>/summary.json`, `<out>/run.log` (timestamps only here) and
`<out>/E-NN/` (runner files). Default `--out`: `out/r6-pipeline/<short HEAD>-<n>` (first unused n >= 1).

| Exit | When |
|---|---|
| 0 | the command did its job; verdict in `outcome`: `complete`, `run_failed`, `entry_hash_mismatch`, `selfcheck_failed` |
| 2 | usage: unknown option, `--jobs` outside 1..4, unknown `--only` id, `--bin-root` with `--dev-bin`, run without binaries |
| 3 | io: registry or experiments file unreadable, `--out` exists and is not empty |
| 5 | validation: registry not JSON, wrong schema, dependency cycle, dependency on an unknown id |

Registry check problems (outcome `selfcheck_failed`): missing entry, duplicate entry, entry not preregistered, cost
differs from the Index, an `arm`/`arms` key. A stale `entry_sha256` gives `entry_hash_mismatch`.
