# Contract: `mg_evidence equiv` commands (MG-907)

All commands use the MG-906 envelope (`--json`) and exit table: 0 done, 2 usage, 3 io, 5 validation, 7 refused.

| command | arguments | result schema | exits |
|---|---|---|---|
| `equiv compare A B` | `[--class D\|S\|P\|I] [--exclude NAME]... [--causes FILE] [--out FILE]` | mg.evidence.equiv.compare/1 | 0 (verdict in result), 2, 3 (folder missing), 5 (causes malformed), 7 (registered/holdout folder, class I statistic) |
| `equiv export` | `--old-rev REV --out DIR [--path P]... [--root DIR]` | mg.evidence.export/1 | 0, 2, 5 (unknown revision, symlink), 7 (path outside scripts/experiments, non-empty DIR) |
| `equiv run` | `--entry Exx --old-rev REV --inputs dev\|synthetic\|planted\|intermediate --bin DIR --out WORK [--seeds LIST] [--input PATH]... [--mock] [--python EXE] [--runner-arg ARG]... [--exclude NAME]... [--root DIR]` | mg.evidence.equiv.run/1 | 0, 2, 3, 5, 7 (any refusal, before any start) |
| `equiv report COMPARISON` | `[--out FILE]` | `{markdown, sha256}` (text mode: the Markdown) | 0, 2, 3, 5 |

Error codes:

- `evidence.refused.holdout`, `evidence.refused.backup`, `evidence.refused.sealed`, `evidence.refused.registered_set`
- `evidence.refused.registered_seed`, `evidence.refused.class_i_run`, `evidence.refused.class_i_statistic`
- `evidence.refused.registered_mode` (a `--runner-arg --bin-root`)
- `evidence.refused.outside_experiments`, `evidence.refused.not_empty`
- `evidence.validation.unknown_revision`, `evidence.validation.causes`
- `evidence.io.missing_folder`

A refusal message names the rule and the argument position. It never lists or opens the refused location.

Default exclusions:

- Always: started_utc, ended_utc, utc, timestamp, duration_s, duration_ms, elapsed_s, elapsed_ms, host, hostname, pid,
  cwd, run_id, run_utc.
- `equiv run` also excludes scripts_r6_sha256 and driving_clean.
