# Data model: MG-297 Offline release regression

## Run manifest (`manifest.json`, schema `midigenesis.release-regression`, version 1)

| Field | Type | Rule |
|-------|------|------|
| feature | string | `MG-297` |
| run_id | string | UTC `yyyyMMddTHHmmssZ` |
| source_revision | string | `git rev-parse HEAD` |
| worktree_dirty | bool | tracked changes present |
| environment | object | os, cmake, git, python, powershell versions |
| notes | string[] | includes "debug tests skipped by owner decision (Debug is built)" |
| steps | Step[] | fixed order (below) |
| verdict | `clean` \| `failed` | `clean` only if every step `passed` |

Step: `name`, `command`, `status` (`passed` \| `failed` \| `skipped`), `exit_code` (null when skipped), `log`
(repo-relative), `log_sha256`, `duration_s`, `finished_utc`.

Order: `configure`, `build-debug`, `build-release`, `test-release`, `core-configure`, `core-build`, `core-test`,
`package`, `package-check`, `offline-smoke`, `evidence-map`.
State transitions: pending → passed | failed; after the first failure all later steps → skipped.

## Smoke report (`offline-smoke.json`, schema `midigenesis.offline-smoke`, version 1)

| Field | Rule |
|-------|------|
| origin, mcp_origin | `package` \| `build-tree` (the full run works under the untracked `build/release-regression/<run-id>`) |
| sample_period_ms, limits | 5; the documented polling blind spot |
| proxy_sink_attempts | int, must be 0 |
| stripped_variable_count | int (names are not recorded: they describe the operator's environment) |
| commands[] | `label`, `origin` (`package`\|`build-tree`), `argv` (exe basename + args), `exit_code`, `expected_exit`, `samples`, `pids_seen`, `endpoints[]`, `violations[]`, `duration_s` |
| verdict | `offline` only when every command matched its expected exit, 0 violations, 0 proxy attempts, samples > 0 |

Endpoint: `proto` (`tcp4`/`tcp6`/`udp4`/`udp6`), `pid`, `state`, `local`, `remote`, `class`
(`loopback` \| `external` \| `listener-external` \| `udp-external`).

## Evidence map (`evidence-map.json`, schema `midigenesis.evidence-map`, version 1)

Per ID (MG-137..MG-301, 165 entries, each exactly once): `id`, `state` (ledger), `spec_dir` (exists or null),
`evidence[]` (existing paths), `evidence_dir` (`.autonomy/evidence/<ID>` if non-empty), `mapped` (bool),
`problems[]` (`missing-path`, `hash-mismatch`, `passed-without-evidence`, `not-in-ledger`).
Summary: `total`, `mapped`, `unmapped[]`, `broken[]`, `mode` (`default`\|`release`), `ok`.
