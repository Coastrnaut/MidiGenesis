# Contract: factory record from-cell and --gate-ref (MG-3771)

## midigenesis factory record from-cell

```
midigenesis factory record from-cell --run RUN --cell N --song DIR [--pool POOL.json] [--gate-ref TEXT]
```

- Reads RUN/run.json, RUN/run-id.json (optional), RUN/envelope.json (only for the build fallback),
  RUN/cells/NNN/request.txt, system.txt (optional), attempt-K/record.json and reply.txt (K the highest attempt), and
  the pool (`--pool`, else RUN/../pool.json).
- Writes DIR/record.json, events.jsonl, request.txt, system.txt (when present), reply.txt. Starts no program, sends
  nothing.
- Prints `from-cell: cell N attempt K header <sha256> fallbacks <n>` on success, then one line `fallback FIELD: SOURCE`
  per fallback.

| Exit | Code | When |
|------|------|------|
| 0 | | written |
| 2 | cli.usage | missing or bad option |
| 3 | cli.io / io.* | a file cannot be read or written |
| 4 | cli.parse | a JSON file is not JSON |
| 5 | factory.from_cell_refused | no attempt, not replied/ok/done, model not reached, mock, void, plugins, wrong cell, cell not planned, a text not matching its recorded sha256 |
| 5 | factory.from_cell_route | the arm route is not cli |
| 5 | factory.from_cell_prompt | the sheet cannot be resolved, or user/system/brief sha256 differ from the plan and pool |
| 5 | factory.from_cell_pool | the pool cannot be used (schema, no brief N) |
| 5 | factory.from_cell_build | no build block and no envelope build |
| 5 | factory.record_exists | DIR holds files |
| 5 | factory.record_* | the header or an event fails the record's own checks |

## midigenesis[_ws] factory run | rerun | interleave --gate-ref TEXT

- TEXT: 1..200 characters, no line break (else `cli.usage`). Recorded in every attempt record's build block as
  gated true / gate_ref TEXT. Without it gated false. `--detach` passes it on. Plan ignores it.
