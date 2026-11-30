# Contract: profile_tool (test tool, mg_core + psapi)

| Command | Behaviour | Exit |
|---|---|---|
| `profile_tool run <repo> <workload> <warmup> <reps>` | child: time one workload, print one `RESULT` line | 0; 1 nondeterministic output or workload error; 2 usage/unknown workload |
| `profile_tool profile <repo> [--warmup W] [--reps N] [--workload X]` | run children, print JSON report (no budgets) | 0 / 1 |
| `profile_tool baseline <repo> --out <file> --revision <sha> --load-note <text>` | adaptive reps (30/3, or 10/2 when a probe exceeds 1 s); refuses an existing `--out` before measuring | 0; 2 usage; 3 exists |
| `profile_tool check <repo> --tier ceiling\|tight [--baseline <file>]` | run children with the tier's reps; compare with baseline; `BUDGET <workload> <stat> PASS\|FAIL value= limit=` | 0; 1 over budget / missing baseline entry; 2 tight tier on an unoptimized build |
| `profile_tool selftest` | statistics and budget logic on synthetic samples | 0 / 1 |

Default baseline: `docs/benchmarks/perf-baseline-v1.json`.
