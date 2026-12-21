# Contract: `midigenesis_ws info DIR [--trace] [--json]`

Always present in the JSON answer:

```json
"interrupted": true,
"interrupted_reason": "the previous session ended without closing the workspace",
"incomplete_branches": ["parallel/batch-3"]
```

`interrupted` is false, the reason "" and the list empty when nothing was interrupted or the song is in use.

With `--trace` also:

```json
"trace": {"schema": "mg.run-trace/1", "recovered": false, "resume_at": 2,
  "steps": [{"number": 2, "session": "ses_..", "task": "tsk_..", "role": "melody", "task_state": "uncertain", "source": "request",
             "id": "att_..", "state": "uncertain", "sent": true, "answer": "none", "candidate": "", "applied": "",
             "duplicate_of": 0, "unknown": true, "abandoned": false}]}
```

The text answer has one line per step and one line that names where to go on. Nothing is written or sent. No prompt or answer text.

# Contract: retry table in docs/guides/ai-composer.md

Rows `| kind | inside one call | stored request |` between the marks `<!-- retry-rules -->` and `<!-- /retry-rules -->`. Second column:
`repeats` or `no`. Third column: `retry_now`, `ask_person`, `pause`, `fail` or `stop`. One row per failure kind; every kind once.
