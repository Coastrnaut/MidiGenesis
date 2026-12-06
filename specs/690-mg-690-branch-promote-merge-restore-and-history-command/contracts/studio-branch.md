# Contract: studio branch, revision and history commands (MG-690, R6-068)

All commands: `midigenesis_ws studio <words> (--project DIR | --input FILE) [--json] [--dry-run] [--base-revision ID]
[--clock UTC] [--seed N]`; also on `midigenesis_studio_core` with `--input FILE` (in-memory copy, nothing persisted).
One `mg.studio.cli/1` envelope; exit codes from the R6-061 table only. Every refusal writes nothing.

| Command | Options | Side effect | base revision |
|---|---|---|---|
| `branch list` | - | read | optional |
| `branch create` | `--name N` (required), `--from REF` (default: head of `--branch`, default main), `--kind draft\|alternative` (default draft) | write | optional |
| `branch switch` | `--branch B` (required) | read | optional |
| `branch diff` | `--from REF` (required), `--to REF` (default: head of `--branch`) | read | optional |
| `branch merge` | `--branch TARGET` (required), `--from SOURCE` (required) | write | required (unless `--dry-run`) |
| `branch promote` | `--branch TARGET` (required), `--promote` (required flag), `--candidate REV\|BRANCH` (required), `--hash HASH` (required) | write | required (unless `--dry-run`) |
| `revision restore` | `--target REF` (required), `--branch B` (default main), `--reason TEXT` | write | optional |
| `revision show` | `--revision ID` (default: head of `--branch`) | read | optional |
| `history list` | `--branch B` (default main), `--limit N` (1..1000, default 50) | read | optional |
| `history search` | `--author user\|agent\|system`, `--role`, `--provider`, `--model`, `--since UTC`, `--until UTC`, `--instrument`, `--section`, `--decision`, `--branch` (filter), `--limit N` (1..1000), `--before SEQ` | read | optional |

REF = revision id, branch name or id (its head) or named version.

## Diagnostics

| Situation | Code | Exit |
|---|---|---|
| success | - | 0 |
| promote without `--promote` | studio.usage.promote | 2 |
| merge/promote without `--branch` | studio.usage.branch | 2 |
| merge/promote without `--base-revision` (no dry run) | studio.usage.base_revision | 2 |
| missing required option / wrong type | studio.usage.params | 2 |
| unknown source / target / branch / revision | ws.merge.unknown, ws.service.branch, ws.service.revision, ws.restore.unknown, ws.switch.unknown, ws.diff.unknown, ws.version.unknown | 2 |
| invalid or duplicate branch name | ws.service.name | 2 |
| invalid search filter | ws.search.query | 2 |
| no common ancestor | ws.merge.no_ancestor | 5 |
| stale base revision | ws.service.stale | 7 |
| conflicts remain (result carries the report) | ws.merge.conflicts | 7 |
| change inside a locked region | ws.merge.conflicts with a conflict of reason `locked` (staged), or ws.merge.locked when only the merged result touches the region | 7 |
| source already merged | ws.merge.nothing | 7 |
| wrong candidate hash / not an assistant candidate | ws.promote.hash / ws.promote.candidate | 7 |
| nothing to restore | ws.restore.nothing | 7 |
| archived branch (switch) | ws.switch.archived | 7 |
| workspace in use | ws.cli.in_use | 7 |

## Results

- merge/promote: the R6-025 report (data-model.md) plus `result.result` {revision, token, sequence, envelope_hash,
  score_hash} when stored; on `ws.merge.conflicts` the same report is the envelope `result` beside `error`.
- restore: {branch, revision, sequence, token, content_hash, score_hash, restored_from {revision, content_hash},
  summary}.
- create: the branch record (data-model.md Branch JSON).
- list: {branches: [Branch JSON + head_sequence]}.
- diff: {from, to, from_hash, to_hash, empty, counts {notes_added, notes_removed, notes_modified, notes_moved, tracks,
  chords, sections, constraints, locks, plan, song}, summary}.
- show / history list: Revision JSON (data-model.md); history list {branch, revisions: [...]}.
- history search: {entries: [History entry JSON], next: cursor (absent on the last page), examined}.
- switch: {branch, head {revision, sequence, content_hash}, undo {can_undo, can_redo, undo_depth, redo_depth},
  pending {sessions, tasks, proposals, checkpoint, draft_keys}, written: false}.

An absent value is omitted, never null (Branch head and forkedFrom, head_sequence, switch checkpoint, show
restore_target and provider, search next), so every result validates against the catalog schema subset.

No command of this feature reports a verdict: `result.outcome` is not used. A refused write (stale base, conflicts,
locked region, nothing to merge or restore) is an error with its exit code, as in R6-025.
