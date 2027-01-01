# Data model: MG-4916

No stored format changes.

| File | Writers | Lock name after | When the lock isn't free |
|---|---|---|---|
| `<run>/events.log` | the runner; `factory watch`; `factory plan` with new limits; accepting a model change | the file | after 2 s the line is added without it; a stall entry is left out |
| `<run>/stall.json` | `factory watch` | none; written after the entry, decides nothing | written only when the log has the entry |
| `<interleave>/progress.tsv` | the interleaved batch | the file | after 2 s the line is added without it |
| `<results>/pointers/<title>.json` | the experiment monitor; the revision store under its lease | the file | after 2 s refused |
| `<results>/pointers/<title>.journal` | the experiment monitor | the file | refused 2 s after the start, nothing changed |
| the key file | the studio's account form | the file | after 2 s refused |

## Lines

- `events.log`: time, kind, cell, attempt, state, code, with a tab between them. Unchanged.
- `progress.tsv`: position, run, cell, state, code, with a tab between them. Unchanged.
- A line added without the lock starts with an extra line end. This can leave an empty line; every reader passes over empty lines.
