# Data model: MG-839

- Ledger (input, read-only): `features[]` with id, name, state, blocker, checks[{tests, log, log_sha256}],
  evidence[str|{path,sha256}], real_validation{state, scope, note, evidence[]}, notes[], divergence, spec_path;
  `round<N>` blocks {baseline_count, new_count, baseline_revision}; updated_utc, current.
- Feature evidence page: header, summary table (state and sub-gate counts), rounds table (only with `round4`), one row
  per feature (ID, Feature link, State, Tests, Evidence, Real validation, Ledger notes truncated to 220 code points).
- Owner review page: blocked/failed table, open sub-gates table, decisions list (records MG-137+, divergence and
  matching notes not starting with an R6 proposal prefix), totals line.
- Baseline digest: {schema midigenesis.baseline-digest, version 1, snapshot, count 136, records{id: sha256(canon)}}.
- Reconciliation: Markdown report + JSON {historical, blocked, superseded_in_scope, real_validation, active}.
- CI run export (input): {databaseId, headSha, status, conclusion, workflowName, url, jobs[{name, steps[]}]}.
- CI run evidence (output): {schema midigenesis.ci-run-evidence, version 1, run_id, head_sha, workflow, status,
  conclusion, url, steps[{job,name,conclusion}], raw_sha256, recorded_by}.
