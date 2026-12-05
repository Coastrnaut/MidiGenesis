# Data model: MG-857

- Watch record (JSON, keys in order): argv (program file name + args), exit_code, expected_exit, timed_out, samples,
  observer_error, pids_seen, endpoints[{proto,pid,state,local,remote,class}], violations, allow_loopback, duration_s,
  ok, stdout_tail, stderr_tail (last 400 code points).
- Smoke report `midigenesis.offline-smoke` v1: origin, mcp_origin, sample_period_ms, proxy_sink_attempts,
  stripped_variable_count, commands[{label, origin, ...watch record, platform_plugin_origin for studio}], verdict
  (offline|failed), limits.
- Pre-acceptance report `midigenesis.offline-pre-acceptance` v1: flag, sample_period_ms, proxy_sink_attempts,
  stripped_variable_count, record, verdict (pass|failed), reason, limits.
- Readiness report `midigenesis.release_readiness` v1: schema, version, ledger_updated_utc, verdict, areas[{key, title,
  status, features, passed, pending, failed, holds, findings[{source,text,blocking}], owner_pending[{id,scope,state,note}],
  context}], release{decision,reason,tags}, owner_decisions{open,decided}, owner_pending, owner_pending_all, errors
  [{rule,id,message}], quality_claim. Area status precedence no-go > pending > hold > go.
- Readiness summary: verdict, decision, areas{key: status}, owner_pending, errors["[RRn] id"].
- Regression manifest `midigenesis.release-regression` v1: schema, version, feature, run_id, source_revision,
  worktree_dirty, kind, environment, notes, steps[{name, command, status (passed|failed|skipped), exit_code, log,
  log_sha256, duration_s, finished_utc}], verdict (running|failed|clean).
- Parity record entry: check, tests, replaces, cases[{case, old{exit,defects,defects_digest}, new{...}}].
