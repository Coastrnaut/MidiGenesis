# Contract: `mg_evidence op replay|report` (MG-958)

```
mg_evidence op replay --session NAME [--sessions DIR] [--root DIR] [--bin DIR] [--fresh DIR] [--cross-build]
mg_evidence op report --session NAME [--sessions DIR] [--root DIR]
mg_evidence op replay <session folder>/transcript.jsonl [options]     (alias of studio.py `replay <transcript>`)
```

Outputs, files and codes equal studio.py's: exit 0 with result outcome replayed or replay_mismatch (the report as
result, plus outcome and step); exit 7 op.replay.unverified, op.replay.fresh_not_empty, op.replay.build_mismatch; exit 3
op.io.input, op.io.no_session.
