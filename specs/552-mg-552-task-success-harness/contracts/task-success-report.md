# Contract: task success report and checker

`scripts/task_success_check.py REPORT [--require id,id] [--record]` and `--selftest DIR`.

The checker accepts a report only when:

1. `schema == "mg.task.success.v1"`, `scripted is true`, `label` contains "scripted" and "not a usability result",
   `method` non-empty.
2. No text field claims a human result (`usability score`, `users found`, `participants`, `SUS`, `satisfaction
   score`, `learnability`).
3. Every required journey is present; each journey's stats equal the values recomputed from its runs (completed,
   completion rate, attempted steps, error steps, step error rate, refused_expected, gap steps).
4. Interaction totals per run equal the sum of step counts, every run of a journey has identical totals, and
   `counts_stable` is true.
5. Every gap step has a non-empty `missing` and an `owner` matching `MG-\d{3}`; a gap step's outcome is `gap`.
6. A run's outcome agrees with its steps and oracles (failed iff an error step or a false oracle).
7. With timing (`counts_only` false): `host.busy_fraction_before` in [0,1], each run has `elapsed_ms > 0`, and
   `time_ms` median/min/max match the runs; with `counts_only` true all timing is null.
8. No string contains a user-profile path (drive letter, then `Users`) or an e-mail address.
9. `--record`: `counts_only` false, `build_config == "Release"`, `runs >= 3`, every journey completion_rate == 1.

Output: `task_success_check: OK journeys=N runs=R` or `task_success_check: FAIL <reason>` (exit 1);
`--selftest DIR`: `task_success_check: selftest OK cases=K`.

Harness exit codes: 0 ok, 1 journey failed / unstable counts / network object, 2 usage or not offscreen, 3 output
exists, 4 another benchmark running (timed runs only), 5 timeout.
