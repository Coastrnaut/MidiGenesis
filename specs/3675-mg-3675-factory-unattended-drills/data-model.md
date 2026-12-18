# Data model: MG-3675

- **runner.lock**: pid, start_time, host, started_at, heartbeat_at, **epoch** (integer, +1 per take; absent = 0).
- **consent.json**: label, route, model, plan_sha256, cells, accepted_at, accepted_at_utc, **cli_version**,
  **binary_sha256**. Missing binary_sha256 is stale (`binary`).
- **usage.json**: five_hour_percent, weekly_percent, read_at, read_at_utc, source, **sends_seen**.
- **attempt budget**: receipt_id, usage_before, usage_source, **usage_after** (object or null), **settled** (bool).
- **recovery.json** (`mg.factory.recovery/1`): state `uncertain`, code `factory.runner_gone`, recovered_at,
  recovered_at_utc, runner_pid, epoch, next_action.
- **events.log** kinds added: `superseded`, `consent_stale`, `unsettled`, `quiet_wait`, `quiet_end` (the code column
  holds the EST time for the quiet kinds).
