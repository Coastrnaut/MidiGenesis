# Data model: MG-4573

- **Arm** (factory.h:57): new optional `usage_points_per_song` (number 0.1..100); absent = no planned estimate. Part of the plan hash.
- **Per-song estimate** (computed, not stored): `{five_hour: points|null, weekly: points|null, from: "records"|"arm"|"none", songs: n}`.
- **Event** in `events.jsonl`: kind `usage_headroom`, cell = the next cell, attempt 0, state `paused`|`stopped`, note = figures and estimate.
- **Halt codes**: `factory.usage_headroom_five_hour` (paused), `factory.usage_headroom_weekly` (stopped).
- States: a refused cell stays `pending` in `status.tsv`; no attempt folder is made for it.
