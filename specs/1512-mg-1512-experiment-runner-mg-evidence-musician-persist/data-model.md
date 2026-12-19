# Data model: Issue report keeps heard excerpt (MG-1512)

### Issue report (data of a `listen` event)

| Field | Type | Rule |
|---|---|---|
| text | text | 1..2000 characters |
| where | text | optional, <= 200 characters |
| excerpt.from_s, excerpt.to_s | number | 0 <= from < to <= song length (s) |
| renderer | text | 1..200 characters |
| heard_utc | text | YYYY-MM-DDTHH:MM:SSZ |
| revision.path, revision.sha256 | text | the last recorded MIDI file and its recorded sha256 |
