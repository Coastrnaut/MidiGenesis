# Contract: first-song task log (MG-1074)

Written as JSON to `$MG_FIRST_SONG_REPORT` when set; otherwise not written.

```json
{
  "schema": "midigenesis.first_song_task/1",
  "evidence_kind": "automated software run on the offscreen platform; not a human observation",
  "routes": [
    {"id": "page", "interactions": 0, "pointer_events": 0, "outbound_connections": 0,
     "steps": [{"id": "describe", "interactions": 1, "elapsed_ms": 0.0, "outcome": "passed", "detail": ""}],
     "completed": true, "elapsed_ms": 0.0, "friction": []},
    {"id": "menu", "...": "same fields"}
  ],
  "export": {"file": "<name>.mid", "sha256": "<hex>", "notes": 0, "parsed": true, "notes_match_song": true},
  "human": {"task_time": "not evaluated", "confusion": "not evaluated", "friction": "not evaluated"}
}
```

- `elapsed_ms` values are measured (QElapsedTimer), never estimated.
- `friction` lists software-observed events only: refusals, unexpected dialogs, focus lost (widget focus null after a
  step).
- No participant identity, rating or listening judgement anywhere.
