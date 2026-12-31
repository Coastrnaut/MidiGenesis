# Data model: MG-5372

No new stored data. One more line can stand in `attempts.jsonl` of an evidence run that failed:

| Field | Value |
|---|---|
| kind | `technical_failure` |
| source | `songs_index`, or `song_copy` when the song itself wasn't copied |
| song | place in the songs folder, `A/u1_s7.mid` |
| reason | code of the append (`io.open`, `io.write`, `io.flush`, `io.disk_full`); `copy_failed` for a copy |
