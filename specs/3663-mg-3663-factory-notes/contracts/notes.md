# Contract: factory notes (MG-3663)

```text
midigenesis factory notes write DIR   # writes DIR/notes.txt; prints "notes: <sha256>"
midigenesis factory notes check DIR   # exit 0 when notes.txt equals the regenerated notes
midigenesis factory notes show DIR    # prints the notes; writes nothing
midigenesis factory record event DIR --kind listen --author-kind person --author NAME --data LISTEN.json
```

| Code | Exit | When |
|------|------|------|
| factory.notes_record | 5 | the record check reports a problem |
| factory.notes_state | 5 | the state is not delivered or held |
| factory.notes_quality | 5 | tool-written text holds a quality phrase (field and phrase named) |
| factory.notes_missing | 5 | check: no notes.txt |
| factory.notes_stale | 5 | check: notes.txt differs from the regenerated notes |
| cli.io | 3 | write failure |

The layout is in data-model.md; the quality phrases are in spec.md Clarifications.
