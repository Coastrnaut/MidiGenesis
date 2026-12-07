# Data model: Paper v2 evidence pack assembly

## Release manifest (`release-manifest.json`, schema `midigenesis.r6.release_manifest.v1`)
| Field | Type | Rule |
|---|---|---|
| schema | string | fixed |
| of_record | bool | true only with `--bin-root` and a matching evidence-build record (FR-011) |
| evidence | object | source_commit, preset, compiler (from evidence-build.json; null when absent) |
| run | object | run folder (root-relative), mode (bin_root, dev_bin, run), summary outcome |
| bundle | object | path (root-relative), sha256, content_root, environment_root, verify outcome |
| selfcheck | object | outcome pass or fail, failed checks by name |
| entries | list of Entry row | exactly one per registry entry, registry order |
| holm | object | families (id, m, p1_named), round_level (m, count, threshold, met) |
| steps | list | name, exit code, outcome for every step in order |
| reproduce | object | outcome (reproduced, differs, wrong_build, not_run) and reason |
| e26 | object | outcome and reason from results/E-26/result.json, or not_run |
| drift | object | outcome (clean, drift, not_run), counts |
| citations | object | outcome, counts, or not_run with exit code |
| outputs | object | sha256 of every written file of the release (README excluded) |

## Entry row
| Field | Rule |
|---|---|
| id, weight, family | from the frozen entry |
| p_raw | result file primary p or null |
| adjusted_p, round_adjusted_p | from family-table.json (contrast with family) or null |
| outcome | support, null, contrary, not_estimable, or null when not run |
| result | `reused`, `re-run`, or `not_run` |
| reason | the not_run or not_estimable reason, else the reuse reason |

## Release check report (schema `midigenesis.r6.release_check.v1`)
| Field | Rule |
|---|---|
| outcome | `verified` or `defects` |
| defects | list of {code, detail}; codes incomplete, hash_mismatch, selfcheck_failed, claim_status_mismatch, holm_mismatch, reproduce_differs |
| findings | drift, citations, claim statuses (reported, never defects) |
