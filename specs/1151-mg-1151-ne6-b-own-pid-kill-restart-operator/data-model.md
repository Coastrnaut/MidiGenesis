# Data model: MG-1151

## Run PID file (`<run>/operator/pids.jsonl`)

One JSON line per started child, appended and flushed in the `onStarted` callback before the child runs.

| Field | Type | Rule |
|---|---|---|
| `pid` | integer | > 0 |
| `start_time` | string | opaque platform start time, compared for equality only |
| `cell_id` | string | MG-1150 cell id |
| `role` | string | `cell_child` (only value now) |
| `started_utc` | string | ISO 8601 |

Missing or unparsable on restart: the driver stops nothing and halts with `ne6.halt.unknown_children`, no send.

## Journal lock file (`<journal dir>/journal.lock`)

`{"pid": <int>, "start_time": "<string>", "taken_utc": "<iso>"}`. States: absent -> held(self) -> released at clean
exit; held(other, alive) -> refuse `ne6.lock_held`; held(other, dead or reused) -> log `lock_holder_dead` -> replay ->
held(self).

## Hold

A journal entry of MG-1079: a block reservation (R_block) or a dispatched, unsettled request (H at w_ue). Never
released by a kill; released only by settlement or block end through the MG-1079 API. Compared in tests as the
canonical JSON of the replayed journal's open holds, before and after each kill and restart.

## Cell resume state (from the MG-1150 cell log after replay)

| State after replay | Action |
|---|---|
| no reservation yet (killed in workspace creation) | restart cell in a new empty workspace, same cell id and position |
| reserved block, cell not dispatched | continue from last checkpoint, same cell id and position |
| dispatched, unsettled request (held) | close cell `stopped: held request`, no send; hold stays |
| settled, cell not closed | continue from last checkpoint |

## Operator record (`OperatorSink`)

Fields: `time_utc`, `block`, `cells_done`, `cells_total`, `pooled_cost_micro_usd`, `stop_class` (one of the design
§11 classes or empty), `message` (fixed text from a closed list). No per-arm field, no Q field. Written to console,
`operator/operator.log` (one line per record, `name=value` pairs) and `operator/status.json` (latest record).

## Q field list (`tests/fixtures/ne6/q-fields.txt`)

One field name per line, no comments: `Q1`..`Q11`, `Q`, and the per-arm Q count field names as MG-1134's sealed cell
record names them (defaults `q_count_gen`, `q_count_pplus`, `q_pass_count` only if MG-1134 defines none), so the scan
looks for the names that really occur in sealed records. sha256 pinned
in the CTest script; a changed list fails the test until the pin is updated in the same commit.

## Stop outcome (platform)

`StopOutcome { stopped, not_alive, pid_reused, failed }` from `stopRecordedProcess`.
