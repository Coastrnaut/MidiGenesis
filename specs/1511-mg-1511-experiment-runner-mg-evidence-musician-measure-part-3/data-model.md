# Data model: Library export batch counts (MG-1511)

### Batch report `mg.evidence.library_batch/1` (`LIB/<name>/batch.json`)

| Field | Type | Rule |
|---|---|---|
| schema | text | `mg.evidence.library_batch/1` |
| batch | text | the batch name |
| counts | object | completed, refused, interrupted, ambiguous, total (whole numbers; the four add up to total) |
| songs | list | one row per song in the order given |
| songs[].song | text | the song folder name |
| songs[].class | text | completed, refused, interrupted or ambiguous |
| songs[].reason | text | delivered, replied, held, provider_refused, uncertain_send, not_sent, failed_failed, failed_timeout, no_midi, midi_changed, record_unreadable, record_broken |
| songs[].file | text | completed only: `<song>.mid` |
| songs[].sha256, bytes | text, number | completed only |
