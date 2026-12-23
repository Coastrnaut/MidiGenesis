# Contract: `mg_evidence lane-cell` (MG-1353)

All commands: `[--json]`; exit 0 done, 2 usage, 3 unreadable or a failed write, 5 the lane must stop, 7 refused with
nothing written. Error codes are `evidence.lane_cell.<code>`. No program is started, no environment variable or
credential is read, nothing is sent.

## lane-cell record

`--run-dir DIR --lane L --cell FILE --attempt-dir DIR --rc N [--key-label K] [--pinned-model M] [--streak-limit N]
--lane-log FILE [--now UTC]`

Reads the cell (`mg.evidence.lane_cell/1`), `<attempt-dir>/wire.jsonl` and `<attempt-dir>/result.json` (only `mock`).
Checks in order (first failure reported, nothing written): cell valid (`cell`), wire log readable and every line a JSON
object ending in a line break (`wire_damaged`), lane log not stopped is NOT required (a stopped lane may still record
the attempt it ran), `cells/<cell>/attempt-<N>.outcome.json` absent (`attempt_exists`), attempt ledger accepts the
event (`evidence.attempt_ledger.order|duplicate|double_halt`). Then writes the outcome file, appends the ledger event and
the `cell_outcome` lane-log line. If the zero-token streak now reaches the limit (default 3), appends `lane_stop
reason=zero_token_streak count=N` and exits 5 (`zero_token_streak`); the records are kept.

Output (`mg.evidence.lane_cell/1` report, `--json`): `{outcome record, streak, stopped}`. Text: `lane-cell: <cell>
attempt <N> <outcome> tokens <n>[ wrong model][ lane stopped]`.

## lane-cell resume

`--run-dir DIR --plan FILE --lane-log FILE [--streak-limit N]`

`--plan` is a JSON array of cell files' ids in plan order (the lane's row list: `[{"cell_id":..}]`). Refuses (7
`lane_stopped`) when the lane log's last `lane_stop`/`streak_clear` line is a `lane_stop`, or when the trailing
zero-token streak after the last `streak_clear` already reaches `--streak-limit` (default 3) even with no `lane_stop`
line (a driver that skipped the stop step). Lists per cell: `run` (no
outcome), `rerun` + `next_attempt` (last outcome `spend_refusal`), `retry_same_key` (last outcome `rate_limit`),
`double_halt` (two spend refusals, `ledger::doubleHalts`), `done` (last outcome `ok`, `failed` or `uncertain`). Order =
plan order.

## lane-cell rerun

`--run-dir DIR --lane L --cell FILE --keys-dir DIR --lane-log FILE [--streak-limit N] [--now UTC]`

Reads the cell's highest attempt outcome. Refuses: `lane_stopped` (same rule as resume); `not_spend_refused` (last outcome not
`spend_refusal`); `rate_limit` (last outcome `rate_limit`: a 429 never switches keys); `no_key_map` (outcome has no key
label, or the lane is not in `lane-keys.json`); `fenced_elsewhere` (next key fenced to another lane);
`spec_exists` (`attempt-<N+1>.json` exists). When the refused key is the lane's last: appends `lane_stop
reason=no_next_key cell=<id>` and exits 5 (`no_next_key`). Else writes `cells/<cell>/attempt-<N+1>.json` = the cell
with `attempt` N+1, `key_label` next key, `backend` `api`, `rerun_of_attempt` N, `attempt_outcome_sha256`; appends
`cell_rerun` to the lane log. Row, brief, seed, settings and order are copied byte-for-value.

## lane-cell streak-clear

`--lane-log FILE --reason CODE [--now UTC]` — appends `streak_clear reason=<CODE>` (CODE: 1..40 of `a-z0-9_`); refuses
`not_stopped` when the lane is not stopped.

## lane-cell fence

`--keys-dir DIR --key K --lane L --reason TEXT --lane-log FILE [--now UTC]`

Reads `lane-keys.json` (`mg.evidence.lane_keys/1`; refused `lane_keys` when damaged, a key in two lanes or a ledger
label in two lanes → `two_writers`); K must be in lane L's keys (`key_not_in_lane`); refuses `fenced_elsewhere` when K
is already fenced to another lane; re-fencing to the same lane is a no-op (exit 0, nothing written). Writes one
`mg.evidence.key_fence/1` line to `key-fences.jsonl` and one `key_fence` lane-log line.

## lane-cell fence-check

`--keys-dir DIR --ledger LABEL=FILE [--ledger LABEL=FILE ...]`

Reads `lane-keys.json`, `key-fences.jsonl` and each key-ring ledger (`format` `mg.keyring_ledger/1`; `keys[].label`,
`keys[].removed`). Refuses (7): `two_writers`; `fenced_key_live` (a fenced key listed with `removed` false in a ledger
whose label is not the fence's ledger) naming ledger label and key label; `unfenced_shared_key` (a key with no fence
listed live in two ledgers: the fence step was skipped); `unknown_ledger` (a label given that no lane
names). Exit 0 prints `fence check: OK (<n> fences, <m> ledgers)`.
