# Data model: Pipeline self-check

## selfcheck.json (schema `midigenesis.r6.selfcheck.v1`)

| Field | Rule |
|---|---|
| outcome | `pass` or `selfcheck_failed` |
| phase | `pre`, `post` or `all` |
| mode | `registered` (bin root) or `dev` |
| checks | list of check lines |

## Check line

| Field | Rule |
|---|---|
| phase | `pre` or `post` |
| check | `entry_hashes`, `fixture_manifest`, `evidence_build`, `outbound_probe`, `results_complete`, `attempt_logs`, `deviations_listed`, `outputs_declared` |
| status | `pass`, `fail` or `skipped` |
| detail | one sentence; names the entry, file, CLI or endpoint on failure; no path outside the run folder, no timing |
| observed | values checked (hashes, version fields, endpoint count); optional |

## selfcheck-probe.json (environment file)

The poll block of the probe (method, interval, samples, achieved interval, bound sweeps, endpoints, error).

## planted-report.json

`{"schema": "midigenesis.r6.selfcheck_planted.v1", "rows": [{defect, expected_check, failed_checks, outcome, exit, ok}],
"clean": {outcome, exit}}`
