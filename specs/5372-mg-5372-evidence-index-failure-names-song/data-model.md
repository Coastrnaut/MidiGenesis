# Data model: MG-5372

No new stored data. One more line can stand in `attempts.jsonl` of an evidence run that failed:

| Field | Value |
|---|---|
| kind | `technical_failure` |
| source | `songs_index` when the rows weren't written, or `song_copy` when the song or a file beside it (its plan or project) wasn't copied |
| song | place in the songs folder of the file concerned: `A/u1_s7.mid`, or `A/u1_s7.mgl` for a file beside the song |
| reason | code of the append (`io.open`, `io.write`, `io.flush`, `io.disk_full`); `copy_failed` for a copy |
