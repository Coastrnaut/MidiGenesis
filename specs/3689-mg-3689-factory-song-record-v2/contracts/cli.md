# CLI contract: MG-3689

```text
midigenesis factory record init DIR --header FILE.json          (accepts mg.factory.song/1 and /2)
midigenesis factory record event DIR --kind result --attempt ATTEMPT_RECORD.json --author-kind K --author NAME
        [--author-version V] [--session S] [--reason TEXT] --file REL [--file REL]...
midigenesis factory record check DIR [--study]
midigenesis factory record show DIR
midigenesis factory post ... [--trace TRACE.json]
```

- `--attempt` needs a version 2 record and kind result, and excludes `--data` (exit 2 otherwise).
- Refusals exit 5 with `[code]` on stderr: factory.record_attempt, factory.record_attempt_mismatch,
  factory.record_route_none, factory.record_study_edit, factory.record_schema. Unreadable file: exit 3; a file that is not JSON: exit 4 (the record commands' existing code).
- `check` and `show` print `flag <code>: <detail>` lines before the summary for version 2 flags; flags never change the exit code.
  With `--study`, the version 2 refusals of data-model.md are problems (exit 5).
- `post --trace` reads an `mg.edit.trace/1` file; another schema is `factory.post_trace` (exit 3, the post command's input-error code), nothing written. For a
  version 1 record the trace file is still schema-checked, but the record events are unchanged.
