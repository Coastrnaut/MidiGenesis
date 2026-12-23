# Contract: stage statuses of `studio song create` and `studio song status`

Both outputs gain:

```json
"stages": {
  "plan":   {"status": "done"},
  "render": {"status": "failed", "code": "studio.validation.no_notes", "message": "the song has no notes"},
  "export": {"status": "failed", "code": "studio.io.output", "message": "...", "files": [{"format": "mid", "written": false}]}
},
"recover": {"plan_sha256": "<64 hex>", "commands": ["studio song create --brief B --resume --until generate --plan-out FILE", "midigenesis mgl compile FILE --out FILE.mid"]}
```

- `recover` appears only when plan is `done` and render `failed`.
- `status` on a record without `stages` gives `"stages_note": "recorded before stage statuses"` and no `stages`.
- Exit codes: no notes 5; a failed write its error's code as today (3 for `studio.io.output`); otherwise unchanged.
- The text output adds one line per stage: "plan: done", "render: failed (studio.validation.no_notes)", ...
