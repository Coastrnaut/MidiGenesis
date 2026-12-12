# Research: MG-1011

## R1 Manual runs that pushes cannot cancel
- Decision: concurrency group with `github.run_id` for workflow_dispatch, `github.ref` otherwise; cancel-in-progress
  as an expression that is false for workflow_dispatch.
- Rationale: GitHub cancels only within one group; a per-run group cannot be superseded. Push behaviour (C54) stays.
- Alternatives: cancel-in-progress false for all (rejected: restores the 1-2 h queue problem of 2026-12-01); a
  separate "record" workflow file (rejected: duplicates 400 lines per platform).

## R2 Non-blocking cache shards
- Decision: job-level `continue-on-error: true` plus a step limit of 20 min with step-level continue-on-error.
- Rationale: job-level continue-on-error keeps a failed job out of the run conclusion; the step limit makes the
  usual cause (slow compile) end the step before the job limit, so the cache save still runs and the job ends green.
  The jobs that depend on it already use `!cancelled()`.
- Alternatives: drop the shards (rejected: cold builds go over the 28/120 min limits); raise the job limit (rejected:
  a timeout-only change, and it does not stop a cancelled shard from turning the run red).

## R3 Slow-test list without new samples
- Decision: read ctest's `Testing/Temporary/CTestCostData.txt` (per-test average cost of the run just made) or the
  JUnit times the shards already write.
- Rationale: data the run already produced; no sampling, no new tool.

## R4 Queue facts
- Decision: `gh api .../actions/runs/<run_id>/jobs` from the last job, job-level `actions: read`.
- Rationale: created/started/completed times are GitHub's own job records; reading them adds no measurement.
- Failure: the step has continue-on-error and prints a warning.

## R5 Check implementation
- Decision: CMake script, line-based: top-level `concurrency:` block, `jobs:` children at indent 2, job keys at
  indent 4, steps at `      - ` (indent 6). Comments stripped before matching.
- Rationale: the repository has no YAML parser in CMake; the three files use a fixed two-space style, and the check
  fails loudly (rule R0) if it finds no jobs, so a format change cannot make it pass vacuously.
- Alternatives: a C++ YAML reader in mg_repo_check (rejected: S1 shared list, larger change for three files).
