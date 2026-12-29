# Data model: MG-5309

No schema change. All tables are those of the workspace schema (0001, 0002).

## Files in the application data folder (the folder of the library)

| Path | What | Written by | Removed by |
|---|---|---|---|
| `compose-calls/calls.sqlite` (and its `-wal`, `-shm`) | the record | the first entry; every later entry | never by the studio; renamed by Start a new count when damaged |
| `compose-calls/running/<12 hex>/workspace.lock` | sign of life of one window (process number, program version, start time) | the window before its first row | the window when it ends in order; else the studio that found it ended, after its rows were changed |
| `compose-calls-begun.txt` | sign of earlier entries; one plain sentence, no path | the first entry, after the store and its period | never |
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

| Sign | Store | State | Compose with Claude |
|---|---|---|---|
| no | none | first time | begins it, then sends |
| no | opens | usable (the sign is written before the next row) | sends |
| no | doesn't open | damaged | nothing sent |
| yes | none, or no period in it | missing | nothing sent |
| yes | opens, has a period | usable | sends |
| yes | doesn't open, or its rows can't be read | damaged; "newer" for `ws.schema.newer`; "busy" for a lock that isn't free in 5 s; "not writable" for a denied write | nothing sent |
