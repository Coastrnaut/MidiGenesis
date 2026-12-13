# Contract: tuning of a song

`studio edit tuning --tuning drop_d|drop_c_sharp|drop_c|standard [--input FILE | --project DIR] [--base-revision ID | --dry-run]`

- Answer: `tuning`, `revision`, `token`, `sequence`, `content_hash`, `score_hash`. One version; no note changes. `standard` removes the tuning.
- Exit 2: no tuning named. Exit 5 (`studio.validation.tuning`): unknown tuning, or the song has it already. Stale version: exit 7.

Remark when a song is opened, once: "bass or guitars play below standard tuning, so the song now has the tuning Drop C; to change or remove it: Edit > Tuning, or studio edit tuning".

Stored as the song's metadata entry `mgl.low_tuned` (MG-3538). A MIDI file does not hold it.
