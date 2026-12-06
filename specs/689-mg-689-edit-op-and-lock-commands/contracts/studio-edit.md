# Contract: studio edit and lock commands (MG-689)

Envelope `mg.studio.cli/1` (R6-061). All commands: `--project DIR | --input FILE`, `--json`, `--dry-run`,
`--branch B` (default main). Write commands need `--base-revision REV` (the head reviewed) unless `--dry-run`.

## edit apply --ops FILE
Result: `{file, sha256, ops, revision, token, sequence, content_hash, score_hash, changed: {added, removed,
modified}, summary}`. `ops` = number of ops applied; `summary` = one line per op (piano-roll edit description).

## lock list [--revision ID]
Result: `{revision, tracks: [{id, name}], sections: [{label, start_bar, bars}], notes: [id], chords: [{index,
symbol}], regions: [{id, start, end, tracks, kinds, reason, scope, text}]}`.

## lock add|remove --kind KIND ...
| kind | add | remove |
|---|---|---|
| track | `--track ID` | `--track ID` |
| section | `--section LABEL` | `--section LABEL` |
| note | `--notes ID,ID,...` | `--notes ID,ID,...` |
| chord | `--chord INDEX` | `--chord INDEX` |
| region | `--start-bar A --end-bar B [--tracks ID,...] --reason TEXT` | `--lock rlN` |

Result: `{kind, lock, revision, token, sequence, content_hash, score_hash}` (`lock` = the lock in words).

## Errors
| case | code | exit |
|---|---|---|
| no --ops, file > 1 MiB | studio.usage.ops | 2 |
| op file missing or unreadable | studio.io.ops | 3 |
| op file not JSON | studio.parse.ops | 4 |
| 0 or > 512 ops, schema violation, unknown note/track, out of range, no-op | studio.validation.ops | 5 |
| op touches a locked track, note, section or region | ws.service.locked (lock named) | 7 |
| base revision missing (not dry run) | studio.usage.base_revision | 2 |
| base revision not the head | ws.service.stale | 7 |
| unknown unit or lock; lock already set; nothing to remove | studio.validation.lock | 5 |
| unknown --kind or a parameter outside its schema (MG-684 parameter check) | studio.usage.params | 2 |
| lock removal without --allow-lock-override | ws.service.lock_override_required | 7 |
| malformed revision id (lock list) | ws.service.revision | 2 |

No command reports a verdict (`result.outcome` unused). Outputs hold file names only, never directory paths.
