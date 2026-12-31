# Contract: `factory song-cost` (MG-4019)

`midigenesis factory song-cost --run DIR [--picks] [--json]` (also in `midigenesis_ws`). Read only.

Exit codes: 0 report written; 2 usage, and every refusal of `factory accepted-cost` (`factory.run`, `factory.accepted_cost_mixed`,
`factory.picks_missing`, `factory.picks_schema`) and `outcome.tally_invalid` (a plan without songs or with a number twice); 3 output
could not be written.

## Text

```text
Costs in USD-eq (API price estimate, not a bill)
run still going, figures so far                              (only while a runner is alive)
This is a mock run: no model answered and every cost is 0.   (only for a mock run)
cell 1 attempts 2 cost 0.300000 USD-eq time 70 s  delivered  Song 1
cell 2 attempts 1 cost 0.400000 USD-eq time 60 s  not delivered  Song 2
total 1.200000 USD-eq
per attempted song 0.400000 USD-eq (total / 3)
per delivered song 0.600000 USD-eq (total / 2)
time per attempt: 4 measured, shortest 30 s, half within 40 s, 90% within 60 s, longest 60 s; 0 without a time
time per delivered song: 2 measured, shortest 50 s, half within 50 s, 90% within 70 s, longest 70 s; 0 without a time
route cli (Claude Code on this computer): 4 attempts, 1.200000 USD-eq, 180 s
3 songs planned, 2 kept, 0 earlier or last requests may have been charged.
2 of 3 kept
kept: cell 1, 3 (the reply is stored whole; this report does not check its chart)
No usable music: the provider refused, or its answer had none: cell 2
```

- With `--picks` "delivered" reads "picked". Without such a song: `per delivered song none: no accepted songs`.
- Without a measured time: `time per attempt: none measured; 4 without a time`. A song with a missing time: `time at least 30 s`, or
  `time unknown` when none is known.
- Only groups that have songs are shown. The other group lines: `may have been charged, no answer: cell 4`,
  `refused before sending: cell 5`, `cancelled: cell 6`, `never tried: cell 7`. When replies of the group without usable music wait
  for a person: `2 of these have a reply that waits for you to read it`.
- Under the line `requests that may have been charged:`, one line per request: `cell 4: timeout (api.timeout)`; the kind is `unknown` when nothing says it.
  A song whose Claude Code ended without a result, or with an error class that nobody knows (`cli.uncertain`, `cli.unknown_error`), stands there too, although its record says failed.
- A request of a batch that expired or was canceled before the provider processed it was sent. Its cell doesn't stand in the lines
  `refused before sending` and `cancelled`; it stands under `sent, but the provider says that it did not process them; their highest
  possible cost stays booked:`, one line per request: `cell 1: timeout (batch.expired)`. An earlier request of a cell stands there too.
- Routes: `cli (Claude Code on this computer)`, `api (the Claude API)`, `mock (no model)`, `unknown (no record names it)`.
- Mock: `2 of 3 kept, 3 of them mock`.

## JSON `mg.factory.song_cost/1`

`{schema, run, unit, mock, accepted_by: "delivered"|"picks", still_going, attempted_songs, accepted_songs, total: Sum,
per_attempted_song: Sum|null, per_accepted_song: Sum|null, per_accepted_reason: ""|"no accepted songs",
latency: {attempts: Dist, accepted_songs: Dist}, routes: [{route, cost: Sum, wall_seconds, wall_missing}],
songs: [{cell, title, accepted, cost: Sum, wall_seconds, wall_missing}],
outcomes: {planned, groups: {<group>: [cell]}, kept_share, mock_songs, replies_to_read, may_have_been_charged: [{cell, kind, code}], not_processed: [{cell, kind, code}]},
errors: [{cell, code, message}]}`

`Sum` is MG-1376's cost object (`usd_eq`, `attempts`, `at_most`, `attempts_at_worst`, `at_least`, `attempts_unknown`). `Dist` is
`{count, min, p50, p90, max, missing}`, the four values null when `count` is 0. `<group>` are MG-2354's stored names; there `refused_before_send` and `cancelled` also hold the
cells whose last request is in `not_processed`.

Differences from the sketch in MG-1338's contract: exit 2 instead of 3 for a run that can't be read (as the sister command), and
"at least" stands in each cost object instead of once at the top.
