# Contract: `studio part alternatives`

`studio part alternatives --track ID --start-bar A --end-bar B [--n 1..5] [--engine ID] [--seed N] [--input FILE | --project DIR] [--base-revision ID | --dry-run]`

- Bars from 0; the end bar is not included (4 and 8 are the bars 5 to 8 of the app). Default: 3 versions, first seed 1.
- Answer: `base_revision`, `track`, `name`, `versions`: for each `id`, `candidate_branch`, `candidate_hash`, `seed`, `notes_removed`, `notes_added`, `event_hash`, in the order of the seeds.
- Warning: fewer different versions than asked for.
- Exit 5 (`studio.validation.part`): wrong numbers, unknown track, bars beyond the song, no note written, only the notes that are there already. Locked or stale: exit 7.
- When storing one version fails, the message says how many were stored before; these stay.
