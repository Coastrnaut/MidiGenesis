# Contract: `midigenesis_ws compose DIR --progress [--json]`

One line per event on the error stream:

```text
[2/5] foundation: running, 0 of 40 parts, 0.0 s
[2/5] foundation: done, 40 of 40 parts, 0.8 s
[4/5] orchestration: partly deferred, 12 of 60 parts, 48 deferred, 1.4 s
[5/5] review: deferred, 0 of 1 rounds, 1 deferred, 0.0 s
```

`, N not accepted` is added when N is above 0.

With `--json` the report on the output stream also has:

```json
"progress": [
  {"stage": "foundation", "index": 2, "of": 5, "state": "done", "planned": 40, "written": 40, "deferred": 0,
   "not_accepted": 0, "seconds": 0.8}
]
```

Rules: one entry per stage in order, each in its final state. Ended song stages: written + deferred + not_accepted = planned.
The sum of `deferred` over the song stages equals the length of `report.time_stop.remaining`. Without `--progress` the key
and the lines are absent and every other byte is as before. Exit codes are unchanged.
