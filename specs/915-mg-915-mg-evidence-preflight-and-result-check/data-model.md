# Data model: MG-915

- **PreflightReport** (schema mg.evidence.preflight/1): entry, mode dry|registered, steps [{step, status
  pass|fail|skipped, detail}], outcome pass|refused, refusal {code, reason} | null, deviations [text], provenance
  {configuration: {clis: {name: {version_json, binary_sha256_informational}}}}, method_gate checked|skipped,
  methods_refused [id], fallback_used id|null.
- **ResultCheck** (schema mg.evidence.result_check/1): entry, outcome valid|invalid, problems [text], cluster_reason
  text|null.
- **WordingReport** (schema mg.evidence.wording/1): files [{file, problems [{line, rule, text}]}], violations n,
  unreadable [file].
- **DeviationReport**: schema midigenesis.r6.deviations.v1 exactly as run_experiment.py deviation_report.
- **PollReport** (schema mg.evidence.poll/1): outcome observed|not_supported|poller_unavailable, reason, interval_ms
  100, bound_interval_ms 1000, method, samples n, exit_code, endpoints [{pid, proto, family, local, remote, state}],
  bound [{pid, local}].
