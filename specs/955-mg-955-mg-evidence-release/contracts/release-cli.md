# Contract: `mg_evidence release`

```text
mg_evidence release assemble [--root DIR] [--out DIR] [--registry FILE] (--bin-root DIR | --dev-bin DIR | --run DIR)
                             [--reproduce-build DIR] [--manuscript FILE] [--studio EXE] [--python EXE] [--json]
mg_evidence release check    [--root DIR] [--release DIR] [--bundle FILE] [--registry FILE] [--json]
```

| exit | meaning |
|---|---|
| 0 | the command did its job; verdict in `outcome` (assembled, assembled_with_findings, run_failed / verified, defects) |
| 2 | usage: unknown option, not exactly one source, `--out` under docs/lab/paper, a refused path (holdout, backup, registered fixture set) |
| 3 | io: run folder missing, manifest missing or unreadable, bundle missing, write failure |
| 5 | validation: malformed registry, a missing required key (plan condition 10 census), naming the key and the file |

- stdout without `--json`: evidence.py's `dumps` document; with `--json`: the mg.evidence.cli/1 envelope, schemas
  docs/cli/schema/evidence-release-manifest.schema.json and evidence-release-check.schema.json.
- Steps (assemble, in order): run-all (unless `--run`), verify, claims holm, claims table, tables, lineage (when
  tables/numbers.md exists), reproduce (when `--reproduce-build` or `--bin-root`), cli-reference, drift-check, citations.
- Child processes: run-all and reproduce's run-all 7200 s, studio program 600 s, `<python> -I
  scripts/experiments/citations.py ...` 900 s; no git, no network.
- Writes: `--out` and the work folder `out/r6-release/<stamp>/`; in `--run` mode `release-table-list.json` in the run
  folder; in of-record mode the run files of re-run entries into the results folder. Never stages, commits, tags or
  publishes.
- Condition 10 classes: plan.md census (each key with its emitter file:line). Condition 5 map: plan.md.
