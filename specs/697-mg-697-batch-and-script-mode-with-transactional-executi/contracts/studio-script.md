# Contract: studio run / studio replay (MG-697)

## studio run
`studio run --script FILE --transcript FILE [--atomic] [--continue-on-error] [--branch TARGET] [--overwrite]
(--project DIR | --input FILE) [--seed N] [--clock UTC] [--dry-run] --json`

- Side effect write; exit codes 0 1 2 3 4 5 6 7 8 9 10 (a failing run exits with its first failing line's code).
- Result: `{outcome, lines, ok, failed, first_failed, target_branch, draft, commit, transcript: {format, bytes, sha256,
  written}}`; outcomes `committed`, `unchanged`, `completed`, `failed`.
- Pre-checks (nothing runs): `studio.usage.script_size` 2, `studio.parse.script` 4, `studio.usage.nested_script` 2,
  `studio.usage.unknown_command` 2, `studio.consent.script_provider` 8, transcript output checks 7/7/3.
- Per line: `studio.usage.script_ref` 2, `studio.usage.script_branch` 2 (atomic), plus the line command's own codes.
- Atomic commit: `ws.service.stale` 7 when the target head moved.

## studio replay
`studio replay --transcript FILE (--input FILE | --project DIR --dry-run) --seed N --clock UTC --json`

- Side effect read; exit codes 0 1 2 3 4 5 7.
- Result: `{outcome: identical|differs, lines, identical, identity_rate, differing: [{line, fields}], build_match}`.
- Refusals: `studio.usage.replay_pins` 2 (seed/clock differ from the header, or the transcript recorded none), `studio.replay.start` 7 (start content hash
  differs), `studio.usage.replay_project` 2 (`--project` without `--dry-run`), `studio.parse.transcript` 4.

## Schema
`docs/cli/schema/studio-script.schema.json`: `$defs` `line` (script line), `header`, `record`, `summary`;
top-level `oneOf` over the three transcript record kinds.
