# Contract: mg_evidence lane-switch (MG-1220)

```text
mg_evidence lane-switch announce --lane L --protocol FILE --lane-log FILE --cell FILE --attempt1-log FILE --run-dir DIR [--now UTC]
mg_evidence lane-switch guard --lane L --run-dir DIR --lane-log FILE --weekly-start P --weekly-now P [--started-backend cli] [--now UTC]
```

Exit: 0 pass; 2 usage; 3 unreadable input; 7 refused (code below), nothing written.

announce checks, in order (first failure wins):

| Code | Condition |
|---|---|
| `lane_switch.cell` | cell file not `mg.evidence.lane_cell/1` or a field missing |
| `lane_switch.already_cli` | cell `backend` is `cli` or `attempt` is not 1 |
| `lane_switch.already_switched` | `<run-dir>/backend-switched.txt` exists |
| `lane_switch.not_named` | no `backend_switch: cli` line for this lane in the protocol |
| `lane_switch.no_last_key_refusal` | cell's last stop line missing or `last_key=no` |
| `lane_switch.rate_limit` | cell's last stop line is `rate_limit` |
| `lane_switch.not_in_advance` | no `protocol_sha256 <sha of protocol>` line before that stop line |
| `lane_switch.attempt1_log_missing` | attempt-1 log unreadable |

On pass, writes `<run-dir>/cells/<safe id>/attempt-2.json`, then `<run-dir>/backend-switched.txt`, then appends the
`backend_switch` line; prints `lane-switch: announced lane=L cell=<id> attempt=2 backend=cli`.

guard: `lane_switch.no_marker` (no explicit start and no marker for this lane), `lane_switch.weekly_limit`
(`now - start >= 5` or `now >= 85`), `lane_switch.usage` (readings not numbers 0..100). On pass appends `cli_cell_guard`
and prints `lane-switch guard: ok lane=L weekly_start=P weekly_now=P`.

`--now` fixes the UTC time for tests; default is the current UTC time.
