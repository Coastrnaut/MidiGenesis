# Contract: planned and song values of an album track (MG-4154)

## Album JSON (mg.album/1)

```json
{"id": "two", "title": "Planted Two", "key": "G major", "tempo": 110, "energy": 0.6, "slot": "unassigned",
 "branch": "brn_...", "song": {"key": "G major", "tempo": 114, "energy": 0.6, "revision": "rev_..."}}
```

- `song` is written only when known; an album without it keeps its canonical bytes and hash.
- `song` on a track without `branch` is refused (ws.album.track). Its key must be an album key, tempo 20..300,
  energy 0..1, revision non-empty.

## `studio album add-track ... --json`

Adds `"plan": PlanEntry` (data-model.md) for the added track beside the existing fields; nothing else changes. For a
planned slot the album keeps key, tempo and energy; for a new slot they are the song's.

## `studio album stage ... --json`

Adds `"plan": [PlanEntry ...]` in album order beside `album`, `record`, `note`; each entry also has `current_version`
(the branch head, when the track has a song) and `line`, its one-line text form:
`plan two: planned G major 110 0.60 | song G major 114 0.60 (rev_...) | differs: tempo`. The record format
(mg.album.stage/2) is unchanged; its `declared` values are now the plan, as the field help already says.

## Help of `studio album stage`

Contains: "A song's real key is the KEY line of the song (its declared key), not a key read from its notes."
