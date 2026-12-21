# Data model: MG-1926

`tests/oracles/metric_family/hand/planted_song.json`:

| Key | Meaning |
|---|---|
| `song` | the oracle's song input (ticks_per_beat, ticks_per_bar, ppq, key, tracks with notes, sections, meters, key_changes, metadata, tempos, chords) |
| `expect` | list of {id, value, tol ("exact" or an absolute number), working} |
