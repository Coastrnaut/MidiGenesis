# Data model: MG-779 (E15)

- Polled attempt record (runner, poll=True): the usual call fields plus `endpoints` [{proto tcp|udp, family 4|6,
  local "addr:port", remote "addr:port" (tcp), state (tcp)}] and `poll` {method, interval_ms 100, samples,
  achieved_interval_ms}.
- Unit: id `<arm>|<fixture id>` (arms `catalog:<command>`, `flow`, `mock`), canary, calls, endpoints, samples,
  canary_egress, canary_outputs, status.
- Result (`result.json` via the runner): outcome support|contrary|not_estimable, reason, primary {metric,
  estimate (endpoints_owned + canary_egress), endpoints_owned, canary_egress, mde, units_observed, by_arm}, secondary
  {poll {method, interval_ms, processes, sampled, achieved_interval_ms_max, limit}, network_counters, payload_categories,
  transcript_content, exclusions, label}, coverage[] (one row per unit not observed: unit, status).
