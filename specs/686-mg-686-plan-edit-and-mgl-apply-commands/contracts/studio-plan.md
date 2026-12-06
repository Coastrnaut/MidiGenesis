# Contract: studio plan commands (MG-686, R6-066)

Envelope, exit table and options: R6-061 (`mg.studio.cli/1`, docs/cli/README.md). Song: `--project DIR` (persistent,
`midigenesis_ws`) or `--input FILE` (in memory). `plan lint` needs no song.

| Command | Side effect | Base revision | Options |
|---|---|---|---|
| `plan show` | read | optional | `--revision ID`, `--branch B` |
| `plan lint` | read | none | `--mgl FILE` (required) |
| `plan diff` | read | optional | `--mgl FILE` (required), `--seed N` (default 1), `--branch B` |
| `plan apply` | write | required (unless `--dry-run`) | `--mgl FILE` (required), `--seed N`, `--replace`, `--branch B` |

## Results

- show: `{revision, plan_state: none|attached|detached, plan_text?, detach_reason?}` (absent values omitted).
- lint: `{file, sha256, errors, warnings, diagnostics: [{source: parse|validation|lint, code, severity, line, column,
  path, message, hint}], lint_rules_run, lint_rules_skipped}`.
- diff: `{file, sha256, seed, from_hash, to_hash, music_hash, change, warnings}`.
- apply: `{file, sha256, seed, revision, token, sequence, content_hash, score_hash, music_hash, plan_state, versions,
  change, warnings}`.
- change: `{by_track: [{track, name, added, removed, modified, moved}], by_section: [{label, start_bar, added, removed,
  modified, moved}], tracks, chords, sections, locks, plan_changed, summary}`.

`file` is the last path component only. Diagnostics carry `line`/`column` for text input and `path` for JSON input.

## Errors (no new exit code; no verdict, `result.outcome` unused)

| Case | Code | Exit |
|---|---|---|
| `--mgl` missing / file over 1 MiB | studio.usage.mgl | 2 |
| apply without `--base-revision` and without `--dry-run` | studio.usage.base_revision | 2 |
| unknown `--revision` | ws.service.revision | 2 |
| plan file unreadable | studio.io.mgl | 3 |
| plan does not parse | studio.parse.mgl (diagnostics in `result`) | 4 |
| validation or lint error | studio.validation.mgl (diagnostics in `result`) | 5 |
| compile failed after checks | ws.plan.invalid / ws.plan.compile | 5 |
| head moved | ws.service.stale | 7 |
| song music not from its current plan, no `--replace` | ws.plan.replace | 7 |
| compile would change a locked unit | ws.service.locked (lock named in the message) | 7 |

Every refusal writes nothing. `--dry-run` runs on a copy; same exit code as the real run.
