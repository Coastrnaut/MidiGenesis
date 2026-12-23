# Contract: the `repeats` and `network` fields (MG-4369)

Applies to: mg.claude_cli.cell_record/1, mg.claude_cli.stream_record/1, mg.factory.attempt/1, the lane plan and lane records
of mg_real_run. The schemas keep their names: the fields are additions, and readers ignore fields they do not know.

```json
"repeats": {
  "limit_requested": 0,
  "limit_confirmed": false,
  "count": 2,
  "lines": [{"attempt": 1, "error": "unknown", "status": null}, {"attempt": 2, "error": "rate_limit", "status": 429}],
  "not_passed": ["CLAUDE_CODE_MAX_RETRIES"]
}
"network": {"came_back": "nothing", "shape": "error_mark", "processed": "unknown"}
```

Rules:
- A record without `repeats` was not measured; it is never read as 0.
- `not_passed` holds names only; values are never written.
- `unknown_events` (stream record) no longer counts `system/api_retry` lines; a total over old and new records is therefore
  not comparable for that one field, and no field was removed or renamed.
- `network` appears only on a network fault; `processed` is always "unknown".
- Failure code `cli.network` (kind network fault, never retryable by itself); factory class `network`, state `uncertain`.

Shown to the person:
- factory status (text): "Claude Code repeated the request N times (errors: ...)" when N > 0; with `--json`, `repeats` of the
  cell whenever measured.
- studio result line: the same sentence when N > 0.
- guides: "CLAUDE_CODE_MAX_RETRIES=0 asked for, not confirmed".
