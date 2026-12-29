# Data model: MG-4573

- **Arm** (factory.h:57): new optional `usage_points_per_song` (number 0.1..100); absent = no planned estimate. Part of the plan hash.
- **Per-song estimate** (computed, not stored): `{five_hour: points|null, from: "records"|"arm"|"none", songs: n}` (2026-12-25: five-hour only; each song's rise divided by
  the average number of this folder's songs going while it ran; a song counts only with a before reading at or before its start and at most 300 s older, an after
  reading at or after its end, and a length above 0).
- **Event** in `events.log`: kind `usage_headroom`, cell = the next cell, attempt 0, state `paused`, note = figures and estimate; kind `usage_wait_own` (2026-12-25), state
  `waiting`, when the next song fits alone and the run waits for one of its own songs to end.
- **Halt code**: `factory.usage_headroom_five_hour` (paused). `factory.usage_headroom_weekly` is removed (ruling 327).
- Going: a song counts as going from its start until it ends, settled or not (spec FR-001); an ended song with no reading after it reserves
  nothing and gives no estimate.
- States: a refused cell stays `pending` in `status.tsv`; no attempt folder is made for it.
- 2026-12-25 (ruling 356): a reading with no five-hour figure is neither a before nor an after reading; `usage_after` may be the full report taken after a reply
  without one (`usage_after_source` the reader). A record with no `ended_at` and a `recovery.json` with `recovered_at` is going until `recovered_at`. Runner state
  `lastEnded` (in memory): the end of this runner's last song that really ended. Event `usage_wait_own`: one per waiting worker and wait.
