# Contract: `midigenesis chart-replace`

```
midigenesis chart-replace REQUEST.json --base PARENT.mgchart [--out NEW.mgchart]
```

Request: `mg.chart.replace/1` (see data-model.md). Exit 0 with a JSON answer on stdout; `--out` is written atomically
only on success. Exit 5 with `[code] message` on stderr on refusal; nothing is written.

Answer: `{schema: "mg.chart.replace.result/1", source, source_sha256, base_sha256, midi_tracks,
scopes: [{lane, section, track, begin_tick, end_tick, added, removed, note_count}]}`; `scopes` lists only written
sections, in lane then section order. An unchanged request returns the parent's bytes and `scopes: []`.

Refusal codes:

| Code | When |
|---|---|
| chart.replace.request | wrong schema, unknown field, empty lists, a lane listed twice, more than 16 lanes |
| chart.replace.stale | the parent bytes do not match `source_sha256` |
| chart.replace.lane | unknown lane code |
| chart.replace.note | a note outside the song or with invalid fields |
| chart.replace.crossing | a note crosses a section boundary and is not a parent crossing note, or a parent crossing note is missing (both named) |
| chart.replace.overlap | a same-pitch overlap in the final lane (lane, pitch, both ticks named) |
| chart.write.* | any refusal of the per-section write (unchanged codes) |
