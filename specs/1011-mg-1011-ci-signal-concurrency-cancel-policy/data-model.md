# Data model: MG-1011

## WorkflowPolicy (one per workflow file)
- `file`: windows-ci.yml | linux-ci.yml | macos-ci.yml
- `concurrency_group`: string; must contain `workflow_dispatch` and `github.run_id` and `github.ref`
- `cancel_in_progress`: expression; must contain `github.event_name != 'workflow_dispatch'`
- `has_dispatch`: `workflow_dispatch:` under `on:` (required)
- `non_blocking_jobs`: set; allowed only {macos-ci: compile}
- `test_job_timeouts`: recorded map {windows-ci.test: 60, linux-ci.test: 60, macos-ci.core: 28, macos-ci.qt: 120}

## Job
- `id`, `timeout_minutes`, `continue_on_error` (job level), `permissions`, `steps[]`

## Step
- `name`, `timeout_minutes`, `continue_on_error`, `if`, `run` text
- Information-only step: name contains "(information only)", `continue-on-error: true`

## Rule result
- `rule` (R0..R8), `workflow`, `job`, `step`, `message`; any result fails the check.
