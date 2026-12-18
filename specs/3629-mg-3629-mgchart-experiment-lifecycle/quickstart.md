# Quickstart: MG-3629

Build Release (agent preset), then run the feature's tests:

```text
ctest --preset agent-ninja-release -R "^(core\.experiment_(controller|rotation_9a|limits|overload|contract|audibility_guard)|cli\.experiment_lifecycle|mcp\.chart_cli_parity|cli\.chart_write|cli\.chart_midi_analysis|governance\.qt_free_core)$"
```

| Test | Shows |
|---|---|
| core.experiment_controller | serial against parallel records, the 124 drill interrupted and resumed with 1 and 2 workers, cancel and resume, timeout, stale plan, parent and receipt, the lease, predicates, refusals, the audibility refusal and the shared credit (SC-1 with the two-worker cap, SC-2, SC-5..SC-8) |
| core.experiment_overload | the forced-overload drill: disk pressure before the third step, `last_good` in run.json, the resume restores from it and matches an uninterrupted run byte for byte; a tampered last-good receipt falls back and runs again (FR-8, SC-4) |
| core.experiment_rotation_9a | the five 9A fixtures (SC-3) |
| core.experiment_limits | the per-step wall limit (state `timeout`, cause `limit.wall_seconds`) and memory limit (`limit.memory`), admission (serial start, QUIET, disk pressure, CPU, unknown token), the worker cap, the exclusive audio lease, budgets at 1 and 2 workers, the 001 interruption (SC-4) |
| cli.experiment_lifecycle | plan, run, status, cancel, inspect, credit and report through the CLI |
| mcp.chart_cli_parity | `chart.experiment` with a controller plan over the review stdio server (plan.md names it `mcp.chart_experiment_lifecycle`; this is the test that covers it) |

By hand (offline, planted observations):

```text
midigenesis lifecycle run plan.json --workspace ws --observations obs
midigenesis lifecycle status ws
midigenesis lifecycle inspect ws
midigenesis lifecycle credit ws verdict.json
```

`status` prints run.json; `inspect` reports the title complete only when every required step is resolved and the run
is completed or retained; `credit` writes credit.json once from a strict-pass verdict and never moves a pointer.
