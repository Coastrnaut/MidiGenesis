# Data model: MG-5309

No schema change. All tables are those of the workspace schema (0001, 0002).

## Files in the application data folder (the folder of the library)

| Path | What | Written by | Removed by |
|---|---|---|---|
| `compose-calls/calls.sqlite` (and its `-wal`, `-shm`) | the record | the first entry; every later entry | never by the studio; renamed by Start a new count when damaged |
| `compose-calls/workspace.lock` | the record lock: held by the one studio that begins or replaces the record | that studio, for that moment | never |
| `compose-calls/migration-backups/` | safety copy that the store makes before it brings an older record to a new form (as with a song) | the first writing call after an update | the person |
| `compose-calls/running/<12 hex>/workspace.lock` | sign of life of one window (process number, program version, start time) | the window before its first row | the window when it ends in order; else the studio that found it ended, after its rows were changed |
| `compose-calls-begun.txt` | sign of earlier entries; one plain sentence, no path | the first entry that may cost, after the store and its period and before its row; again when such rows stand without it (ruling 596) | never |
| `compose-calls/calls.sqlite.damaged-<UTC time>` | a damaged record, kept | Start a new count after a yes | the person |

## Rows

- **Period** (`provider_budgets`, kind session): label `MainWindow::spendPeriod()`, all limits 0 (the person's limits are in the span).
- **Request** (`provider_attempts`): role `generate_compose`, profile `claude:<profile id>` or `claude`, model, states below.
- **Events**: `budget.count_restarted` (MG-4650); `compose.interrupted_told` (new): subject = the request's id, payload `{"actor": ...}`.

## States of a request

```text
reserved --mark before the send--> dispatched --answer--> completed | failed_sent | cancelled
reserved --mark failed, or the studio ended--> failed_unsent (costs nothing, not named)
dispatched --the studio ended--> uncertain, code budget.interrupted (highest possible cost, named until told)
```

## State of the record, as looked at

The sign is read first, then the store, opened for reading only. The first row that fits holds.

| Sign | Store | State | Compose with Claude | Start a new count |
|---|---|---|---|---|
| no | no file, or a file without tables | first time | begins it, then sends | only this window's count; makes nothing |
| yes | no file, or a store without a period | missing | nothing sent | question, then replaced |
| yes | a file without tables | damaged | nothing sent | question, then replaced |
| any | `ws.store.corrupt` at the open, or when rows are read or written | damaged | nothing sent | question, then replaced |
| any | a database of another program | damaged | nothing sent | question, then replaced |
| any | tables without a valid version (`ws.schema.version`) | damaged | nothing sent | question, then replaced |
| any | `ws.schema.newer` | newer | nothing sent | only this window's count; the file stays |
| any | an older schema (`ws.store.read_only` from the open for reading) | usable; the first writing call upgrades it | sends | restart event |
| any | opens (without the sign: also without a period; the sign is written before the next row) | usable | sends | restart event |
| any | `ws.store.busy` for 5 seconds | busy | nothing sent | nothing changed |
| any | a write is denied (`ws.store.permission`, `ws.store.disk_full` or `ws.store.read_only` from a writing call, or a folder or lock file that can't be made) | not writable | nothing sent | nothing changed |
| any | every other error (`ws.store.permission` or `ws.store.io` while reading, `ws.store.open`, a failed upgrade, ...) | not usable now | nothing sent | nothing changed |

"Without tables" and "another program" have the same code in the store (`ws.store.not_workspace`). An open for the integrity check only tells them apart: it opens
a file without tables and refuses the other one. The words of an error are never compared.

If "not usable now" stays, the person can move the file away. It is then missing, and Start a new count works; the guide says so.
