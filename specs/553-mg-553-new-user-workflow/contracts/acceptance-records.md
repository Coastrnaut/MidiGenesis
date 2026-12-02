# Contract: acceptance records (extension of the MG-552 report contract)

The checker (`scripts/task_success_check.py`) additionally rejects a report when a run's `acceptance` entry:

1. has a status other than `met`, `not_met` or `gap`, or an empty `condition` or `evidence`;
2. is `not_met` while the run outcome is not `failed`;
3. is `gap` while the run has no gap step;
4. repeats a condition within one run, or the runs of one journey list different conditions.

`--require-acceptance journey:condition=status[;...]` (optional) requires a condition to have that status in every run
of the journey. Fixtures: `task_success_accept_notmet.json`, `task_success_accept_gap.json` (negative).
