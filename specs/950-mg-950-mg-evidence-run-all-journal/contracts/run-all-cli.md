# Contract: `mg_evidence run-all` (MG-950)

```text
mg_evidence run-all [--out DIR] [--dry-run] [--only Exx] [--rerun-all] [--jobs N] (--bin-root DIR | --dev-bin DIR)
                    [--root DIR] [--registry FILE] [--clock T] [--python EXE] [--json]
mg_evidence run-all --resume RUN-DIR (--bin-root DIR | --dev-bin DIR) [--root DIR] [--registry FILE] [--python EXE] [--json]
test-only, inert unless given: --test-pause-file FILE --test-pause-at N, --test-no-verify, --test-probe-cmd JSON
```

| case | stdout | exit |
|---|---|---|
| `--dry-run` | plan (evidence_plan.v1) | 0 |
| registry check fails | the check document with schema evidence_summary.v1 and entries_run 0 | 0 |
| run finished (any verdict) | summary (outcome complete, run_failed, entry_hash_mismatch, selfcheck_failed) | 0 |
| damaged journal record before the last | {schema, run_id, outcome stale_journal, reason} | 0 |
| a missing required runner key in any entry | summary (that entry failed `missing_key: ...`) | 5 |
| `--jobs` outside 1..4; `--bin-root` with `--dev-bin`; `--resume` with `--out`, `--dry-run` or `--rerun-all`; no binaries without `--dry-run`; `--only` not registered | `error: <evidence.py text>` on stderr | 2 |
| output folder exists and is not empty; `--resume` folder without journal.jsonl | `error: ...` | 3 |
| malformed registry; dependency cycle | `error: ...` | 5 |

- Without `--json` the document is evidence.py's bytes. With `--json` it is wrapped in the mg.evidence.cli/1 envelope
  (schema docs/cli/schema/evidence-run-all.schema.json).
- Each entry runs as `mg_evidence run --entry Exx --root ROOT --out RUN/E-NN (--bin-root DIR | --dev-bin DIR)
  [--clock T] [--python EXE]` (contract specs/951-*/contracts/run-entry-cli.md), with a 7200 s timeout and runner.log
  as `stdout + "\n--- stderr ---\n" + stderr`.
- Every option first passes MG-908's secret-like refusal (exit 5, `evidence.validation.secret_like`).
- Keys read from other programs (condition 10): see plan.md "Research condition 10 census".
- Verdict tests print `r7_run_all: OK` only when every comparison is identical and every planted failing verdict
  failed as expected.
