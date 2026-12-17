# Data Model: MG-3664

## Candidate
- `cell` (int), `dir` (folder name), `title` (brief.title or "(untitled)")
- `facts`: `bpm` (number or null), `metre`, `feel`, `family`, `scale` (text or "unknown")
- `midi`: relative path in the song folder, and its `sha256`

## picks.json (mg.factory.picks/1)
- `schema`, `rule` ("farthest-point/1"), `count` (asked), `picked` (number written)
- `weights`: {"tempo_span": 40, "categories": ["family","metre","scale","feel"]}
- `candidates`: list of {cell, dir, facts}, sorted by cell
- `skipped`: list of {dir, reason}, where reason is one of record, state, midi
- `picks`: list of {order, cell, dir, file, midi_sha256}

## Folder layout
```text
RUN/0 Play first/
  01 - song 0003 - Title.mid ...
  READ ME.txt
  0 Play first.m3u8
  picks.json
  earlier picks/1/...   (only after a second pick)
```
