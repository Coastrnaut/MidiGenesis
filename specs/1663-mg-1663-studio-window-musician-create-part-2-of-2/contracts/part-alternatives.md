# Contract: `studio part alternatives`

`studio part alternatives --track ID --start-bar A --end-bar B [--n 1..5] [--engine ID] [--seed N] [--input FILE | --project DIR] [--base-revision ID | --dry-run]`

- Bars from 0; the end bar is not included (4 and 8 are the bars 5 to 8 of the app). Default: 3 versions, first seed 1.
- Answer: `base_revision`, `track`, `name`, `versions`: for each `id`, `candidate_branch`, `candidate_hash`, `seed`, `notes_removed`, `notes_added`, `event_hash`, in the order of the seeds.
- Warning: fewer different versions than asked for.
- Exit 5 (`studio.validation.part`): wrong numbers, unknown track, bars beyond the song, no note written, only the notes that are there already. Locked or stale: exit 7.
- When storing one version fails, the message says how many were stored before; these stay.
- Two versions are different when a note in the bars has another place, length, pitch or loudness.
- Without `--engine`: the engine that made the part. A part that no engine made (written by hand or by an AI) uses `drums_rock` for drums, `bass_root_fifth` for a bass and `contour_arch` for all others.
- Key: the one that counts at the first chosen bar (amendment 001).
