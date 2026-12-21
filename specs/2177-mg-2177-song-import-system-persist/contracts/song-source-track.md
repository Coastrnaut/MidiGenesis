# Contract: source track of an imported part (MG-2177)

## Song JSON (per track)

```json
{ "id": 4, "name": "keys", "source": {"port": 0, "channel": 2}, "source_track": 2, "notes": [] }
```

- `source_track`: integer 0..65535, present only for imported parts. Absent → not imported. Other values → load fails
  with `schema.range` "track source_track must be 0..65535".

## note.hanging finding (extra fields)

| Field | When | Value |
|---|---|---|
| `smf_track` | warning names a track (unchanged) | 0-based index |
| `source_track` | warning names a track | 0-based index (same as smf_track) |
| `source_track_name` | the import report names the track | the SMF track name |

Message: when located, "note N had no note-off; the import closed it at tick T (source track K 'name')"; when not
located, "... (source track K 'name')" appended likewise. K is 1-based; `'name'` is left out when unknown or empty.
