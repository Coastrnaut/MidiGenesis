# Contract: shared presentation model and dispatcher (MG-392)

## PresentationModel

| Call | Result |
|---|---|
| `publish(rev, nullptr, ro)` | `shell.publish.no_song`; view unchanged |
| `publish(rev, song, ro)` same as current | ok, no notification, serial unchanged |
| `publish(rev', song, ro)` changed | serial + 1; song listeners notified once |
| `read(view)` | current SongView; view recorded at current serial |
| `allViewsCurrent()` | true iff every attached view read the current serial |
| `setWorkspace(w)` / `setLevel(l)` | true and one view notification when changed; song view untouched |

## CommandDispatcher::dispatch(id, source, expectedRevision)

| Condition (first match) | Code | Handler called |
|---|---|---|
| id not registered | `shell.command.unknown` | no |
| enabled check false | `shell.command.disabled` | no |
| needsSong and nothing published | `shell.command.no_song` | no |
| mutatesSong and view read-only | `shell.command.read_only` | no |
| expectedRevision given and != current | `shell.command.stale` | no |
| otherwise | handler result | once |

Every dispatch (refused or not) appends `{id, source, revision, code}` to the log.
