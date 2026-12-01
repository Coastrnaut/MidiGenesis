# Data model: MG-443 Region locks

`Composition::metadata["locks.regions"]` = compact JSON array sorted by id, present only when non-empty:

```json
[{"end":30720,"id":"rl1","kinds":["chords","controls","notes"],"reason":"final melody - keep","scope":"section","start":15360,"tracks":[]}]
```

| Field | Rule |
|---|---|
| id | "rl" + decimal 1..999999, unique |
| start, end | integer ticks, 0 <= start < end <= 2^40 |
| tracks | stable track ids (ascending, unique); empty = all tracks |
| kinds | non-empty subset of {notes, controls, chords}, sorted |
| reason | 1..200 bytes UTF-8, no control characters |
| scope | section, track, chord, note or range (display only) |
| at most 256 locks |

Protected material of lock L in song S:
- notes: on tracks covered by L (by id), every note with `start < L.end && start + max(duration,1) > L.start`;
- controls: on covered tracks, events with `L.start <= tick < L.end`;
- chords: events with `start < L.end && start + max(duration,1) > L.start`.

Violation "region:<id>": for any kind of L, the protected material differs between before and after (multiset of full
items including ids; for tracks, items grouped by track id). Exempt when the before-summary key "region:<id>#<digest>"
is in the exempt list (the person removed or changed L).

Lock summary: `regions` = "<id>#<digest>" for each lock (digest = first 16 hex of SHA-256 of the lock's canonical JSON),
or ["malformed#<16 hex of the raw value>"] when the metadata cannot be parsed. JSON key "regions" written only when
non-empty. Malformed before-data: any change of anything other than the `locks.regions` value is "region:malformed".

Changed locks: a lock whose range, tracks, kinds or reason changes keeps its id but gets a new summary key; the old key is exempt in that version (the person's lock change), and the new definition is enforced from the next version.
