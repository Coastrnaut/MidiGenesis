# CLI contract: mg_repo_check subcommands of batch R6-276

Common: `mg_repo_check <subcommand> [--root DIR] [--self-test] <arguments>`. Exit 0 valid, 1 violations (or a failed
self-test case, or an uncaught-exception case as in Python), 2 unreadable input or usage error. No new exit code is introduced.
`--self-test` (framework) runs the fixture table from `<root>/tests/fixtures/perf` plus the planted over-budget cases
and prints `<subcommand> self-test: OK (N cases)`.

| Subcommand | Arguments | Pass line (stdout) | Defect lines |
|---|---|---|---|
| `perf-baseline` | `REPORT [REPORT ...] [--baseline \| --smoke]`, `--selftest DIR` | `perf_baseline_check: OK n=<reports>`; `perf_baseline_check: selftest OK cases=12` | `ERROR <file>: <reason>`; `ERROR selftest <fixture> (<mode>): accepted=<b>, expected <b>`; `ERROR selftest personal path accepted` |
| `frame-budget` | `REPORT [--record \| --smoke]`, `--selftest DIR` | `frame_budget_check: OK rows=<n>`; `... selftest OK cases=10` | `ERROR <file>: <reason>` |
| `interaction-latency` | same | `interaction_latency_check: OK rows=<n>`; `... selftest OK cases=18` | same |
| `workspace-scale` | same | `workspace_scale_check: OK sizes=<n> plans=<m>`; `... selftest OK cases=10` | same |
| `memory-budget` | same | `memory_budget_check: OK rows=<n>`; `... selftest OK cases=8` | same |
| `startup-resume` | same | `startup_resume_check: OK rows=<n>`; `... selftest OK cases=10` | same |
| `performance-gate` | `run RUN_DIR [--contaminated REPORT=REASON]...`, `check GATE_JSON`, `--selftest DIR`; all take `[--manifest M]` | run: `performance_gate: run <name>: <n> metrics, regressions <r>, missing <m>, complete <True\|False>` (exit 1 when regressions or missing); check: `performance_gate: OK metrics=<n> regressions=<r>`; `performance_gate: selftest OK cases=6` | `ERROR <reason>`; `ERROR manifest unreadable (<kind>)` (exit 2); `ERROR unreadable (<kind>)` (exit 2) |

Unreadable report: `ERROR <file>: unreadable (<Python exception name>)`, exit 2.

CTest registrations (names unchanged): see spec Context table; pass expressions unchanged.
